#include "nx_convert.h"
#include "quickjs.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>
#include <errno.h>
#include <sys/stat.h>
#include <dirent.h>
#ifdef _WIN32
#include <direct.h>
#else
#include <unistd.h>
#endif
#ifdef _WIN32
#include <direct.h>
#define MKDIR(p) _mkdir(p)
#else
#define MKDIR(p) mkdir(p,0777)
#endif
#ifdef __SWITCH__
#define ASSETS "romfs:/converter/"
#else
#define ASSETS "romfs/converter/"
#endif

#ifndef NX_PROFILE_ROOT
#define NX_PROFILE_ROOT "sdmc:/switch/gtav-nx/data/user"
#endif
#define NX_DEFAULT_PROFILE "B13EBABEBABEBABE"

static int nx_is_dir(const char *path) {
    struct stat st;
    return stat(path,&st)==0 && S_ISDIR(st.st_mode);
}

static int nx_mkdir_one(const char *path) {
    if(MKDIR(path)==0 || errno==EEXIST) return nx_is_dir(path)?0:-1;
    return -1;
}

static int nx_mkdir_p(const char *path) {
    char buf[768];
    if(!path || strlen(path)>=sizeof(buf)) return -1;
    snprintf(buf,sizeof(buf),"%s",path);
    char *start=strchr(buf,':');
    start=start?start+1:buf;
    for(char *p=start;*p;p++) {
        if(*p!='/') continue;
        if(p==start) continue;
        *p=0;
        if(nx_mkdir_one(buf)) {*p='/';return -1;}
        *p='/';
    }
    return nx_mkdir_one(buf);
}

static int nx_copy_checked(const char *src,const char *dst) {
    FILE *in=fopen(src,"rb"),*out=NULL;
    if(!in) return -1;
    out=fopen(dst,"wb");
    if(!out) {fclose(in);return -1;}
    unsigned char buf[65536];size_t n;int ok=1;
    while((n=fread(buf,1,sizeof(buf),in))>0) if(fwrite(buf,1,n,out)!=n){ok=0;break;}
    if(ferror(in) || fflush(out)!=0) ok=0;
    int in_close=fclose(in);
    int out_close=fclose(out);
    if(in_close!=0 || out_close!=0) ok=0;
    if(!ok) {remove(dst);return -1;}
    return 0;
}

static void nx_utf16_title(const unsigned char *p,size_t n,char *out,size_t cap,int be) {
    size_t di=0;
    if(!out || !cap) return;
    out[0]=0;
    for(size_t i=0;i+1<n && di+4<cap;i+=2) {
        unsigned u=(unsigned)p[i+be]|((unsigned)p[i+1-be]<<8);
        if(!u) break;
        if(u<0x80) out[di++]=(char)u;
        else if(u<0x800) {out[di++]=(char)(0xc0|(u>>6));out[di++]=(char)(0x80|(u&63));}
        else {out[di++]=(char)(0xe0|(u>>12));out[di++]=(char)(0x80|((u>>6)&63));out[di++]=(char)(0x80|(u&63));}
    }
    out[di]=0;
}

static void nx_read_title(const char *save,const char *header,char *out,size_t cap) {
    unsigned char b[328];
    out[0]=0;
    // XCONTENT_AGGREGATE_DATA has a big-endian display name. NX bodies do not have a PC prefix.
    FILE *f=fopen(header?header:save,"rb");
    if(f) {
        size_t n=fread(b,1,sizeof(b),f);
        fclose(f);
        if(header && n==328) nx_utf16_title(b+8,256,out,cap,1);
        if(!header && n>=264 && memcmp(b,"PSIN",4)) nx_utf16_title(b+4,256,out,cap,0);
    }
    if(!out[0]) snprintf(out,cap,"(untitled)");
}

static int nx_header_name(const char *path,char *out,size_t cap) {
    unsigned char b[328];
    FILE *f=fopen(path,"rb");
    if(!f) return -1;
    size_t n=fread(b,1,sizeof(b),f);
    int bad=ferror(f);
    fclose(f);
    if(bad || n!=sizeof(b)) return -1;
    size_t i=0;
    while(i<42 && b[264+i]) i++;
    if(!i || i>=cap) return -1;
    memcpy(out,b+264,i);out[i]=0;
    return 0;
}

static void nx_progress(const char *title,char *out,size_t cap) {
    snprintf(out,cap,"unknown");
    for(const char *p=title;*p;) {
        if(*p<'0'||*p>'9'){p++;continue;}
        const char *q=p+strspn(p,"0123456789");
        if((*q=='.'||*q==',') && q[1]>='0' && q[1]<='9') {
            q++;q+=strspn(q,"0123456789");
        }
        size_t len=(size_t)(q-p)+1;
        if(*q=='%' && len<cap){memcpy(out,p,len);out[len]=0;return;}
        p=q;
    }
}

void nx_source_meta(const char *path,char *title,size_t tc,char *progress,size_t pc) {
    nx_read_title(path,NULL,title,tc);
    nx_progress(title,progress,pc);
}

int nx_slot_name(const char *s) {
    return strlen(s)==9 && !strncmp(s,"SGTA500",7) && strspn(s+7,"0123456789")==2 && atoi(s+7)<=14;
}

int nx_find_profile(char *profile,size_t cap) {
    if(profile && cap) profile[0]=0;
    char preferred[768];
    snprintf(preferred,sizeof(preferred),"%s/%s/545408A7",NX_PROFILE_ROOT,NX_DEFAULT_PROFILE);
    if(nx_is_dir(preferred)) {if(profile&&cap)snprintf(profile,cap,"%s",preferred);return 0;}
    DIR *d=opendir(NX_PROFILE_ROOT);if(!d) return -1;
    struct dirent *e;int found=-1;
    while((e=readdir(d))) {
        if(strlen(e->d_name)!=16 || strspn(e->d_name,"0123456789abcdefABCDEF")!=16 ||
           !strcmp(e->d_name,"0000000000000000")) continue;
        char p[768];snprintf(p,sizeof(p),"%s/%s/545408A7",NX_PROFILE_ROOT,e->d_name);
        if(nx_is_dir(p)){
            if(!found){if(profile&&cap)profile[0]=0;found=-1;break;}
            if(profile&&cap)snprintf(profile,cap,"%s",p);
            found=0;
        }
    }
    closedir(d);return found;
}

int nx_scan_profile(const char *profile,NxTargetSave *out,int cap) {
    if(!profile||!out||cap<=0||!nx_is_dir(profile)) return -1;
    int count=0;
    for(int slot=0;slot<15 && count<cap;slot++) {
        NxTargetSave *it=&out[count];memset(it,0,sizeof(*it));
        snprintf(it->slot,sizeof(it->slot),"SGTA500%02d",slot);
        char dir[640];
        if(snprintf(dir,sizeof(dir),"%s/00000001/%s",profile,it->slot)>=(int)sizeof(dir))return -1;
        if(snprintf(it->save_path,sizeof(it->save_path),"%s/%s",dir,it->slot)>=(int)sizeof(it->save_path) ||
           snprintf(it->header_path,sizeof(it->header_path),"%s/Headers/00000001/%s.header",profile,it->slot)>=(int)sizeof(it->header_path))return -1;
        struct stat st;
        if(stat(dir,&st)!=0) {
            if(errno!=ENOENT)return -1;
            if(stat(it->header_path,&st)!=0){if(errno!=ENOENT)return -1;continue;}
        }
        if(stat(it->save_path,&st)==0 && S_ISREG(st.st_mode)){
            it->size=(long long)st.st_size;it->present=1;
        }
        it->header_ok=nx_header_name(it->header_path,it->header_name,sizeof(it->header_name))==0 &&
                      !strcmp(it->header_name,it->slot);
        nx_read_title(it->save_path,it->header_path,it->title,sizeof(it->title));
        nx_progress(it->title,it->progress,sizeof(it->progress));count++;
    }
    return count;
}

// Only touch the filename field of known manual slots. Preserve optional trailing data.
static int repair_headers(const char *profile,const char *backup) {
    NxTargetSave *slots=calloc(15,sizeof(*slots));
    if(!slots)return -1;
    int count=nx_scan_profile(profile,slots,15),fixed=0;
    if(count<0)goto failed;
    for(int i=0;i<count;i++) {
        NxTargetSave *it=&slots[i];
        if(!it->present || it->header_ok || !nx_slot_name(it->header_name))continue;
        char saved[840],tmp[768],check[16],field[42]={0};
        snprintf(saved,sizeof(saved),"%s/%s.header.before-repair",backup,it->slot);
        snprintf(tmp,sizeof(tmp),"%s.gta5save.part",it->header_path);
        if(nx_copy_checked(it->header_path,saved)||nx_copy_checked(saved,tmp))goto failed;
        memcpy(field,it->slot,9);
        FILE *f=fopen(tmp,"r+b");
        int ok=f && !fseek(f,264,SEEK_SET) && fwrite(field,1,sizeof(field),f)==sizeof(field);
        if(f && fclose(f))ok=0;
        if(!ok||nx_header_name(tmp,check,sizeof(check))||strcmp(check,it->slot)||remove(it->header_path)) {
            remove(tmp);goto failed;
        }
        if(rename(tmp,it->header_path)){nx_copy_checked(saved,it->header_path);goto failed;}
        fixed++;
    }
    free(slots);return fixed;
failed:
    free(slots);return -1;
}

int nx_repair_profile(const char *profile,const char *root,char *msg,size_t cap) {
    char dir[768];
    if(!nx_is_dir(profile)||nx_mkdir_p(root)) {snprintf(msg,cap,"Check profile and backup directory");return -1;}
    for(int i=0;i<1000;i++){
        if(snprintf(dir,sizeof(dir),"%s/%llu_repair_%03d",root,(unsigned long long)time(NULL),i)>=(int)sizeof(dir))break;
        if(MKDIR(dir)){if(errno==EEXIST)continue;break;}
        int n=repair_headers(profile,dir);
        snprintf(msg,cap,"%s %d\nBackup: %s",n<0?"Repair incomplete. Status":"Corrected headers",n,dir);
        return n<0?-1:0;
    }
    snprintf(msg,cap,"Cannot create backup folder");return -1;
}

int nx_install_slot(const char *profile,const char *export_root,int slot,
                    const char *backup_root,char *message,size_t cap) {
    if(!profile||!nx_is_dir(profile)||!export_root||slot<0||slot>14){snprintf(message,cap,"Invalid target");return -1;}
    char ss[16],src_save[768],src_header[768],target_dir[768],target_save[768],target_header[768];
    snprintf(ss,sizeof(ss),"SGTA500%02d",slot);
    snprintf(src_save,sizeof(src_save),"%s/%s/00000001/%s/%s",export_root,ss,ss,ss);
    snprintf(src_header,sizeof(src_header),"%s/%s/Headers/00000001/%s.header",export_root,ss,ss);
    snprintf(target_dir,sizeof(target_dir),"%s/00000001/%s",profile,ss);
    snprintf(target_save,sizeof(target_save),"%s/%s",target_dir,ss);
    snprintf(target_header,sizeof(target_header),"%s/Headers/00000001/%s.header",profile,ss);
    struct stat st;char header_name[16];
    if(stat(src_save,&st)!=0||stat(src_header,&st)!=0||nx_header_name(src_header,header_name,sizeof(header_name))||strcmp(header_name,ss)) {
        snprintf(message,cap,"Converted files are missing or the header points to another slot");return -1;
    }
    char header_dir[768];snprintf(header_dir,sizeof(header_dir),"%s/Headers/00000001",profile);
    if(nx_mkdir_p(target_dir)||nx_mkdir_p(header_dir)){snprintf(message,cap,"Cannot create gtav-nx save folders");return -1;}
    char backup_dir[768]={0};time_t now=time(NULL);
    if(!backup_root || nx_mkdir_p(backup_root)) {snprintf(message,cap,"Cannot create backup directory");return -1;}
    for(unsigned int serial=0;serial<1000;serial++) {
        char stamp[96];snprintf(stamp,sizeof(stamp),"%llu_SGTA500%02d_%03u",(unsigned long long)now,slot,serial);
        snprintf(backup_dir,sizeof(backup_dir),"%s/%s",backup_root,stamp);
        if(stat(backup_dir,&st)==0) {backup_dir[0]=0;continue;}
        if(errno!=ENOENT || nx_mkdir_one(backup_dir)) {backup_dir[0]=0;break;}
        break;
    }
    if(!backup_dir[0]) {snprintf(message,cap,"Cannot create a unique backup folder");return -1;}
    char old_save[768],old_header[768];int had_save=stat(target_save,&st)==0,had_header=stat(target_header,&st)==0;
    snprintf(old_save,sizeof(old_save),"%s/%s",backup_dir,ss);
    snprintf(old_header,sizeof(old_header),"%s/%s.header",backup_dir,ss);
    if(had_save && nx_copy_checked(target_save,old_save)){snprintf(message,cap,"Save backup failed");return -1;}
    if(had_header && nx_copy_checked(target_header,old_header)){snprintf(message,cap,"Header backup failed");return -1;}
    char tmp_save[800],tmp_header[800];snprintf(tmp_save,sizeof(tmp_save),"%s.gta5save.part",target_save);snprintf(tmp_header,sizeof(tmp_header),"%s.gta5save.part",target_header);
    if(nx_copy_checked(src_save,tmp_save)||nx_copy_checked(src_header,tmp_header)) {
        remove(tmp_save);remove(tmp_header);snprintf(message,cap,"Staging failed. Backup: %s",backup_dir);return -1;
    }
    if((had_save && remove(target_save))||rename(tmp_save,target_save)||
       (had_header && remove(target_header))||rename(tmp_header,target_header)) {
        remove(tmp_save);remove(tmp_header);
        if(had_save){remove(target_save);nx_copy_checked(old_save,target_save);} else remove(target_save);
        if(had_header){remove(target_header);nx_copy_checked(old_header,target_header);} else remove(target_header);
        snprintf(message,cap,"Install failed, backup kept at %s",backup_dir);return -1;
    }
    int repaired=repair_headers(profile,backup_dir);
    if(repaired<0){snprintf(message,cap,"Installed %s, header repair incomplete. Backup: %s",ss,backup_dir);return -1;}
    snprintf(message,cap,"Installed %s\nBackup: %s\nCorrected duplicate slot headers: %d",ss,backup_dir,repaired);return 0;
}

static unsigned char *read_bytes(const char *path,size_t max,size_t *n) {
    FILE *f=fopen(path,"rb");
    if(!f) return NULL;
    long len=fseek(f,0,SEEK_END)==0 ? ftell(f) : -1;
    unsigned char *p=NULL;
    if(len>0 && (size_t)len<=max && !fseek(f,0,SEEK_SET)) {
        p=malloc(len+1);
        if(p && fread(p,1,len,f)!=(size_t)len) {free(p);p=NULL;}
        if(p) {p[len]=0;*n=(size_t)len;}
    }
    fclose(f);
    return p;
}

static int publish_file(const char *path,const unsigned char *p,size_t n) {
    FILE *f=fopen(path,"wb");
    if(!f) return -1;
    int ok=fwrite(p,1,n,f)==n && fflush(f)==0;
    if(fclose(f)!=0 || !ok) return -1;
    size_t size=0;
    unsigned char *check=read_bytes(path,n,&size);
    ok=check && size==n && !memcmp(p,check,n);
    free(check);
    return ok?0:-1;
}

// Create an isolated export and publish both files with one directory rename.
static int nx_remove_tree(const char *path) {
    DIR *d=opendir(path);
    if(!d) return remove(path)==0 || errno==ENOENT ? 0 : -1;
    struct dirent *e;int rc=0;char p[768];
    while((e=readdir(d))) {
        if(e->d_name[0]=='.') continue;
        snprintf(p,sizeof(p),"%s/%s",path,e->d_name);
        struct stat st;if(stat(p,&st)!=0){rc=-1;continue;}
        if(S_ISDIR(st.st_mode)){if(nx_remove_tree(p))rc=-1;}
        else if(remove(p))rc=-1;
    }
    closedir(d);if(rmdir(path)&&errno!=ENOENT)rc=-1;return rc;
}

static int publish(const char *root,int slot,unsigned char *save,size_t n,
                   unsigned char *hdr,char *msg,size_t cap,int replace_existing) {
    char dir[512],final[512],path[624];
    if(strlen(root)>450) return -1;
    snprintf(final,sizeof(final),"%s/SGTA500%02d",root,slot);
    snprintf(dir,sizeof(dir),"%s/.SGTA500%02d.partial",root,slot);
    struct stat st;
    if(stat(final,&st)==0) {
        if(!replace_existing || nx_remove_tree(final)) {snprintf(msg,cap,"Output exists or unavailable: %s",final);return -1;}
    } else if(errno!=ENOENT) {snprintf(msg,cap,"Output unavailable: %s",final);return -1;}
    if((MKDIR(root) && errno!=EEXIST) || MKDIR(dir)) {
        snprintf(msg,cap,"Check export directory: %s",dir);return -1;
    }
    const char *sub[]={"00000001","Headers","Headers/00000001"};
    for(int i=0;i<3;i++) {
        snprintf(path,sizeof(path),"%s/%s",dir,sub[i]);
        if(MKDIR(path)) goto fail;
    }
    snprintf(path,sizeof(path),"%s/00000001/SGTA500%02d",dir,slot);
    if(MKDIR(path)) goto fail;
    snprintf(path,sizeof(path),"%s/00000001/SGTA500%02d/SGTA500%02d",dir,slot,slot);
    if(publish_file(path,save,n)) goto fail;
    snprintf(path,sizeof(path),"%s/Headers/00000001/SGTA500%02d.header",dir,slot);
    if(publish_file(path,hdr,328) || rename(dir,final)) goto fail;
    snprintf(msg,cap,"%s\n%zu bytes + 328 bytes",final,n);
    return 0;
fail:
    snprintf(msg,cap,"Incomplete export: %s",dir);return -1;
}

static int timeout(JSRuntime *rt,void *arg) {
    (void)rt;
    return time(NULL)>*(time_t *)arg;
}

static int load_js(JSContext *ctx,const char *name) {
    char path[160];
    snprintf(path,sizeof(path),ASSETS "%s",name);
    size_t size=0;
    unsigned char *src=read_bytes(path,128*1024,&size);
    if(!src) return -1;
    JSValue mod=JS_Eval(ctx,(char *)src,size,name,JS_EVAL_TYPE_MODULE|JS_EVAL_FLAG_COMPILE_ONLY);
    free(src);
    int fail=JS_IsException(mod);
    JS_FreeValue(ctx,mod);
    return fail?-1:0;
}

static int bind_buffer(JSContext *ctx,JSValue global,const char *name,const char *path) {
    size_t n=0;
    unsigned char *p=read_bytes(path,NX_LIMIT,&n);
    if(!p) return -1;
    JSValue ab=JS_NewArrayBufferCopy(ctx,p,n);
    free(p);
    if(JS_IsException(ab)) return -1;
    return JS_SetPropertyStr(ctx,global,name,ab)<0?-1:0;
}

static int nx_export_internal(const char *source,const char *root,int slot,char *message,size_t cap,int replace_existing) {
    snprintf(message,cap,"Invalid slot or insufficient memory");
    if(slot<0 || slot>=15) return -1;
    JSRuntime *rt=JS_NewRuntime();
    if(!rt) return -1;
    time_t now=time(NULL),deadline=now+90;
    JS_SetMemoryLimit(rt,128*1024*1024);
    JS_SetMaxStackSize(rt,384*1024);
    JS_SetInterruptHandler(rt,timeout,&deadline);
    JSContext *ctx=JS_NewContext(rt);
    if(!ctx) {JS_FreeRuntime(rt);return -1;}
    JSValue global=JS_GetGlobalObject(ctx),body=JS_UNDEFINED,header=JS_UNDEFINED;
    int rc=-1;
    const char *modules[]={"aes.js","pso.js","compat.js","builder.js","convert.js","output.js","toolbox.js"};
    for(size_t i=0;i<sizeof(modules)/sizeof(*modules);i++) {
        snprintf(message,cap,"Cannot load %s",modules[i]);
        if(load_js(ctx,modules[i])) goto error;
    }
    snprintf(message,cap,"Cannot read input or template (16 MiB max)");
    if(bind_buffer(ctx,global,"src",source) || bind_buffer(ctx,global,"tpl",ASSETS "tu27-template.psin")) goto done;
    char stamp[32]="01/01/26 00:00:00";
    struct tm *tm=localtime(&now);
    if(tm) strftime(stamp,sizeof(stamp),"%m/%d/%y %H:%M:%S",tm);
    JS_SetPropertyStr(ctx,global,"idx",JS_NewInt32(ctx,slot));
    JS_SetPropertyStr(ctx,global,"stamp",JS_NewString(ctx,stamp));
    static const char driver[]=
        "import {toolbox} from './toolbox.js';globalThis.run=toolbox;";
    JSValue mod=JS_Eval(ctx,driver,sizeof(driver)-1,"entry.js",JS_EVAL_TYPE_MODULE);
    if(JS_IsException(mod)) goto error;
    JS_FreeValue(ctx,mod);
    static const char call[]=
        "globalThis.TextEncoder=class{encode(s){return Uint8Array.from(s,c=>c.charCodeAt(0))}};"
        "globalThis.TextDecoder=class{decode(b){return String.fromCharCode(...new Uint16Array(b.buffer,b.byteOffset,b.length/2))}};"
        "const res=run(new Uint8Array(src),new Uint8Array(tpl),idx,stamp);"
        "globalThis.body=res.save.slice().buffer;globalThis.header=res.header.slice().buffer;";
    JSValue result=JS_Eval(ctx,call,sizeof(call)-1,"convert",JS_EVAL_TYPE_GLOBAL);
    if(JS_IsException(result)) goto error;
    JS_FreeValue(ctx,result);
    body=JS_GetPropertyStr(ctx,global,"body");
    header=JS_GetPropertyStr(ctx,global,"header");
    size_t n=0,h=0;
    unsigned char *b=JS_GetArrayBuffer(ctx,&n,body),*p=JS_GetArrayBuffer(ctx,&h,header);
    snprintf(message,cap,"Invalid output");
    if(b && p && n && n<=NX_LIMIT && !(n%16) && h==328)
        rc=publish(root,slot,b,n,p,message,cap,replace_existing);
    goto done;
error: {
    JSValue err=JS_GetException(ctx);
    const char *str=JS_ToCString(ctx,err);
    if(str && !JS_IsNull(err)) snprintf(message,cap,"%s",str);
    JS_FreeCString(ctx,str);
    JS_FreeValue(ctx,err);
}

done:
    JS_FreeValue(ctx,body);JS_FreeValue(ctx,header);JS_FreeValue(ctx,global);
    JS_FreeContext(ctx);JS_FreeRuntime(rt);
    return rc;
}

int nx_export(const char *source,const char *root,int slot,char *message,size_t cap) {
    return nx_export_internal(source,root,slot,message,cap,0);
}
int nx_export_replace(const char *source,const char *root,int slot,char *message,size_t cap) {
    return nx_export_internal(source,root,slot,message,cap,1);
}
