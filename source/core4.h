#pragma once
/* Fixed, user-supplied files only. No game executable or RPF is edited here. */
#include <stdio.h>
#include <string.h>
#include <strings.h>
#include <sys/stat.h>
#include <errno.h>
#include <dirent.h>
#include <mbedtls/sha256.h>
#ifdef _WIN32
#include <direct.h>
#define C4_MKDIR(p) _mkdir(p)
#else
#define C4_MKDIR(p) mkdir(p,0777)
#endif
#ifndef C4_ROOT
#define C4_ROOT "sdmc:/"
#endif
#ifndef C4_ROM
#define C4_ROM "romfs:/patches/core4/"
#endif
#define C4_GAME "0100b00b51230000"
#define C4_CONTENT_DIR C4_ROOT "atmosphere/contents/" C4_GAME
#define C4_PATCH_DIR C4_ROOT "atmosphere/exefs_patches"
#define C4_IPS_NAME "680ae3362fdd13a93848465cf1865e108c89ce09.ips"
#define C4_MG_HASH "db97307619f2dd536f06c38703721e6164470742a81522edfb273778937e650f"
#define C4_MAX 1604
enum { C4_TITLES, C4_CONTENTS, C4_IPS };
typedef struct {
    const char *src, *dst, *sha;
    size_t size;
} Core4File;
static const Core4File c4_files[] = {
    {C4_ROM "main.npdm.4core.bin", C4_ROOT "atmosphere/titles/" C4_GAME "/exefs/main.npdm",
     "bb4e5775535c280e546891be4e145e55d354cf5ef6b35cc9f0aea3a522bf2079",1604},
    {C4_ROM "main.npdm.4core.bin", C4_CONTENT_DIR "/exefs/main.npdm",
     "bb4e5775535c280e546891be4e145e55d354cf5ef6b35cc9f0aea3a522bf2079",1604},
    {C4_ROM C4_IPS_NAME, C4_PATCH_DIR "/core4/" C4_IPS_NAME,
     "0e48e44c2406646cefd902a9235bc51040291bab7c39cddfeb4320ced84d036c",29}
};
typedef enum {
    C4_EMPTY, C4_OLD, C4_INSTALLED, C4_PRESENT, C4_MG, C4_CUSTOM, C4_PENDING, C4_ERROR
} Core4State;
typedef struct { char tmp[192], bak[192], record[192]; } Core4Paths;

static Core4Paths c4_paths(int id) {
    Core4Paths paths;
    const char *dst=c4_files[id].dst;
    snprintf(paths.tmp,sizeof(paths.tmp),"%s.core4.part",dst);
    snprintf(paths.bak,sizeof(paths.bak),"%s.core4.bak",dst);
    snprintf(paths.record,sizeof(paths.record),"%s.core4.sha256",dst);
    return paths;
}

/* Missing, regular, or unsafe/unreadable. */
static int c4_exists(const char *p) {
    struct stat st;
    if(stat(p,&st))return errno==ENOENT?0:-1;
    return S_ISREG(st.st_mode)?1:-1;
}
static int c4_default_path(void) {
    struct stat st;
    if(c4_exists(c4_files[C4_CONTENTS].dst))return C4_CONTENTS;
    if(c4_exists(c4_files[C4_TITLES].dst))return C4_TITLES;
    return !stat(C4_CONTENT_DIR,&st) && S_ISDIR(st.st_mode)?C4_CONTENTS:C4_TITLES;
}
static int c4_parents(const char *dst) {
    char path[192];
    snprintf(path,sizeof(path),"%s",dst);
    for(char *p=path+strlen(C4_ROOT);*p;p++)if(*p=='/') {
        struct stat st;
        *p=0;
        if(stat(path,&st)) {
            if(errno!=ENOENT || C4_MKDIR(path))return -1;
        } else if(!S_ISDIR(st.st_mode))return -1;
        *p='/';
    }
    return 0;
}
static int c4_read(const char *path,void *data,size_t len) {
    FILE *fp=fopen(path,"rb");
    if(!fp)return -1;
    int ok=fread(data,1,len,fp)==len && fgetc(fp)==EOF && !ferror(fp);
    return fclose(fp)==0 && ok?0:-1;
}
static int c4_write(const char *path,const void *data,size_t len) {
    if(c4_exists(path)!=0)return -1;
    FILE *fp=fopen(path,"wb");
    if(!fp)return -1;
    int ok=fwrite(data,1,len,fp)==len && !fflush(fp);
    if(fclose(fp) || !ok) {remove(path);return -1;}
    return 0;
}
static void c4_hex(const unsigned char *bytes,char out[65]) {
    static const char digits[]="0123456789abcdef";
    for(int i=0;i<32;i++){
        out[2*i]=digits[bytes[i]>>4];out[2*i+1]=digits[bytes[i]&15];
    }
    out[64]=0;
}
static int c4_digest(const char *path,char out[65]) {
    unsigned char buf[4096],digest[32];
    FILE *fp=fopen(path,"rb");
    if(!fp)return -1;
    mbedtls_sha256_context ctx;
    mbedtls_sha256_init(&ctx);
    int failed=mbedtls_sha256_starts_ret(&ctx,0);
    size_t n;
    while(!failed && (n=fread(buf,1,sizeof(buf),fp)))
        failed=mbedtls_sha256_update_ret(&ctx,buf,n);
    if(ferror(fp) || !feof(fp))failed=1;
    if(!failed)failed=mbedtls_sha256_finish_ret(&ctx,digest);
    mbedtls_sha256_free(&ctx);
    if(fclose(fp) || failed)return -1;
    c4_hex(digest,out);
    return 0;
}
static int c4_valid(const Core4File *file,const unsigned char *data) {
    unsigned char digest[32];char hex[65];
    if(mbedtls_sha256_ret(data,file->size,digest,0))return 0;
    c4_hex(digest,hex);
    return !strcmp(hex,file->sha);
}
static int c4_matches(const Core4File *file,const char *path) {
    unsigned char data[C4_MAX];
    return !c4_read(path,data,file->size) && c4_valid(file,data);
}
static int c4_active(Core4State state) {
    return state==C4_INSTALLED || state==C4_PRESENT || state==C4_MG;
}
/* A 64-byte record holds the old SHA-256 or dashes for a clean install. */
static int c4_record_valid(const Core4Paths *p,int has_old) {
    char expected[65],actual[65];
    if(c4_read(p->record,expected,64))return 0;
    if(has_old) {
        if(c4_digest(p->bak,actual))return 0;
    } else memset(actual,'-',64);
    return !memcmp(expected,actual,64);
}
static Core4State c4_inspect(int id) {
    const Core4File *file=&c4_files[id];
    Core4Paths p=c4_paths(id);
    int live=c4_exists(file->dst),bak=c4_exists(p.bak),rec=c4_exists(p.record);
    if(live<0 || bak<0 || rec<0)return C4_ERROR;
    if(c4_exists(p.tmp) || (bak && !rec))return C4_PENDING;
    if(rec) {
        if(!live || !c4_matches(file,file->dst) || !c4_record_valid(&p,bak))return C4_PENDING;
        return C4_INSTALLED;
    }
    if(!live)return C4_EMPTY;
    char hash[65];
    if(c4_digest(file->dst,hash))return C4_ERROR;
    if(!strcmp(hash,file->sha))return C4_PRESENT;
    if(id==C4_IPS)return C4_OLD;
    if(!strcmp(hash,C4_MG_HASH))return C4_MG;
    /* Recognize the exact three-core base without changing custom permissions. */
    unsigned char data[C4_MAX];
    if(!c4_read(file->dst,data,file->size) && data[0x443]==2 && data[0x623]==2) {
        data[0x443]=data[0x623]=3;
        if(c4_valid(file,data))return C4_OLD;
    }
    return C4_CUSTOM;
}

/* Atmosphere searches patch subfolders by build ID. Leave other packs alone. */
static int c4_other_ips(char *out,size_t cap) {
    snprintf(out,cap,"%s",C4_PATCH_DIR);
    struct stat st;
    if(stat(C4_PATCH_DIR,&st))return errno==ENOENT?0:-1;
    DIR *dir=opendir(C4_PATCH_DIR);
    if(!dir)return -1;
    int result=0;
    for(;;) {
        errno=0;
        struct dirent *ent=readdir(dir);
        if(!ent){if(errno)result=-1;break;}
        const char *name=ent->d_name;
        if(!strcmp(name,".") || !strcmp(name,"..") || !strcasecmp(name,"core4"))continue;
        char sub[512];
        int n=snprintf(sub,sizeof(sub),"%s/%s",C4_PATCH_DIR,name);
        if(n<0 || (size_t)n>=sizeof(sub) || stat(sub,&st)){result=-1;break;}
        if(!S_ISDIR(st.st_mode))continue;
        n=snprintf(out,cap,"%s/%s",sub,C4_IPS_NAME);
        if(n<0 || (size_t)n>=cap){result=-1;break;}
        result=c4_exists(out);
        if(result)break;
    }
    closedir(dir);
    return result;
}
typedef enum {
    C4_OK, C4_NO_CHANGE, C4_BLOCKED, C4_NEED_NPDM, C4_HAS_IPS,
    C4_DUPLICATE, C4_BAD_SOURCE, C4_WRITE_FAILED, C4_RECOVER
} Core4Result;

static Core4Result c4_install_file(int id,int old) {
    const Core4File *file=&c4_files[id];
    Core4Paths p=c4_paths(id);
    unsigned char data[C4_MAX];
    if(c4_read(file->src,data,file->size) || !c4_valid(file,data))return C4_BAD_SOURCE;
    char record[65];
    memset(record,'-',64);
    if((old && c4_digest(file->dst,record)) || c4_parents(file->dst) ||
       c4_write(p.tmp,data,file->size))return C4_WRITE_FAILED;
    int recorded=0,moved=0;
    if(!c4_matches(file,p.tmp) || c4_write(p.record,record,64))goto fail;
    recorded=1;
    if(old) {
        if(c4_exists(p.bak) || rename(file->dst,p.bak))goto fail;
        moved=1;
    }
    if(!c4_record_valid(&p,old) || c4_exists(file->dst) || rename(p.tmp,file->dst))goto fail;
    if(c4_matches(file,file->dst))return C4_OK;
    if(rename(file->dst,p.tmp))return C4_RECOVER;
fail:
    if(moved && (c4_exists(file->dst) || rename(p.bak,file->dst)))return C4_RECOVER;
    if((recorded && remove(p.record)) || remove(p.tmp))return C4_RECOVER;
    return C4_WRITE_FAILED;
}
static Core4Result c4_restore_file(int id) {
    const Core4File *file=&c4_files[id];
    Core4Paths p=c4_paths(id);
    int old=c4_exists(p.bak);
    if(old<0 || !c4_record_valid(&p,old) || c4_exists(p.tmp) || rename(file->dst,p.tmp))return C4_WRITE_FAILED;
    if(old && rename(p.bak,file->dst)) {
        if(c4_exists(file->dst) || rename(p.tmp,file->dst))return C4_RECOVER;
        return C4_WRITE_FAILED;
    }
    if(remove(p.record) || remove(p.tmp))return C4_RECOVER;
    return C4_OK;
}
/* Recheck immediately after confirmation. Never turn an install into a removal. */
static Core4Result c4_change(int id,int npdm,int undo,char *detail,size_t cap) {
    if(npdm<0 || npdm>C4_CONTENTS || (id!=npdm && id!=C4_IPS))return C4_BLOCKED;
    const Core4File *file=&c4_files[id];
    snprintf(detail,cap,"%s",file->dst);
    Core4State state=c4_inspect(id);
    if(undo) {
        if(state!=C4_INSTALLED)return C4_BLOCKED;
        if(id!=C4_IPS) {
            Core4State ips=c4_inspect(C4_IPS);
            if(c4_active(ips) || ips==C4_PENDING || ips==C4_ERROR)return C4_HAS_IPS;
        }
        return c4_restore_file(id);
    }
    if(c4_active(state))return C4_NO_CHANGE;
    if(state!=C4_EMPTY && state!=C4_OLD)return C4_BLOCKED;
    if(id==C4_IPS) {
        if(!c4_active(c4_inspect(npdm)))return C4_NEED_NPDM;
        int other=c4_other_ips(detail,cap);
        if(other)return other>0?C4_DUPLICATE:C4_BLOCKED;
        snprintf(detail,cap,"%s",file->dst);
    } else if(c4_active(c4_inspect(1-id)))return C4_BLOCKED;
    return c4_install_file(id,state==C4_OLD);
}
