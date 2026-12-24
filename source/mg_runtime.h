#pragma once
#include <stdio.h>
#include <string.h>
#include <errno.h>
#include <sys/stat.h>
#ifdef _WIN32
#include <direct.h>
#define MG_MKDIR(p) _mkdir(p)
#else
#define MG_MKDIR(p) mkdir(p,0777)
#endif
#ifndef MG_ROOT
#define MG_ROOT "sdmc:/"
#endif
#ifndef MG_SOURCE
#define MG_SOURCE "romfs:/builtin_mods/megatard/"
#endif
#define MG_EXE MG_ROOT "atmosphere/contents/0100b00b51230000/exefs/"
#define MG_HOOK MG_ROOT "switch/gtav-scripthook/"
static const char *const mg_src[]={MG_SOURCE "main.npdm",MG_SOURCE "subsdk5",MG_SOURCE "ragemenu.snb"};
static const char *const mg_dst[]={MG_EXE "main.npdm",MG_EXE "subsdk5",MG_HOOK "bindings/ragemenu.snb"};
typedef struct {int changed[3],old[3];char bak[3][256];} MgInstall;
static int mg_equal(const char *a,const char *b){
    FILE *x=fopen(a,"rb"),*y=fopen(b,"rb");
    unsigned char l[4096],r[4096];int ok=0;
    while(x && y){
        size_t n=fread(l,1,sizeof(l),x),m=fread(r,1,sizeof(r),y);
        if(m!=n || memcmp(l,r,n))break;
        if(!n){ok=feof(x)&&feof(y)&&!ferror(x)&&!ferror(y);break;}
    }
    if(x)fclose(x);
    if(y)fclose(y);
    return ok;
}
static int mg_restore(MgInstall *t){
    int failed=0;
    for(int i=2;i>=0;i--)if(t->changed[i]){
        if(remove(mg_dst[i]) && errno!=ENOENT){failed=1;continue;}
        if(t->old[i] && rename(t->bak[i],mg_dst[i]))failed=1;
        else t->changed[i]=0;
    }
    return failed;
}
static int mg_prepare(MgInstall *t,char *msg,size_t cap){
    const char *dirs[]={MG_ROOT "atmosphere/contents/0100b00b51230000/exefs",MG_ROOT "switch/gtav-scripthook",MG_HOOK "bindings"};
    const long sizes[]={1604,128243,448};
    struct stat st;
    memset(t,0,sizeof(*t));
    for(int i=0;i<3;i++){
        if(stat(mg_src[i],&st)||st.st_size!=sizes[i]){snprintf(msg,cap,"Check %s",mg_src[i]);return -1;}
        if(!stat(mg_dst[i],&st)){
            if(!S_ISREG(st.st_mode))goto fail;
            t->old[i]=1;
            if(i==0 && !mg_equal(mg_src[i],mg_dst[i])){
                snprintf(msg,cap,"main.npdm 与内置版本不同。请保留原件并先核对 SD 权限。\nDifferent main.npdm. Existing file preserved. See docs/MG11.");
                return -1;
            }
        }else if(errno!=ENOENT)goto fail;
    }
    for(int i=0;i<3;i++){
        char dir[256];snprintf(dir,sizeof(dir),"%s",dirs[i]);
        if(MG_MKDIR(dir) && errno!=EEXIST)goto fail;
    }
    for(int i=0;i<3;i++){
        if(t->old[i] && mg_equal(mg_src[i],mg_dst[i]))continue;
        char tmp[256];snprintf(tmp,sizeof(tmp),"%s.mg11.part",mg_dst[i]);
        if(!stat(tmp,&st)||errno!=ENOENT)goto fail;
        if(t->old[i]){
            unsigned j=0;
            for(;j<1000;j++){
                snprintf(t->bak[i],sizeof(t->bak[i]),"%s.mg11.%03u.bak",mg_dst[i],j);
                if(stat(t->bak[i],&st)){if(errno!=ENOENT)goto fail;break;}
            }
            if(j==1000)goto fail;
        }
        FILE *x=fopen(mg_src[i],"rb");
        if(!x)goto fail;
        FILE *y=fopen(tmp,"wb");
        if(!y){fclose(x);goto fail;}
        unsigned char buf[4096];size_t n;int ok=1;
        while((n=fread(buf,1,sizeof(buf),x)))if(fwrite(buf,1,n,y)!=n){ok=0;break;}
        if(ferror(x))ok=0;
        fclose(x);
        if(fclose(y)||!ok||!mg_equal(mg_src[i],tmp)){remove(tmp);goto fail;}
        if(t->old[i] && rename(mg_dst[i],t->bak[i])){remove(tmp);goto fail;}
        t->changed[i]=1;
        if(rename(tmp,mg_dst[i])){remove(tmp);goto fail;}
    }
    return 0;
fail:
    snprintf(msg,cap,"ScriptHookV-NX install failed. %s",mg_restore(t)?"Check .mg11 backups manually.":"Check SD space, paths and .part files.");
    return -1;
}
