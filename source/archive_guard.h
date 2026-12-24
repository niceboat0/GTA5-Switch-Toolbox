#pragma once
#include <stdio.h>
#include <string.h>
#include <sys/stat.h>
#include <errno.h>

typedef struct { char live[768],backup[800],part[800]; } ArchiveGuard;

static int archive_copy(const char *src,const char *dst,void (*tick)(void)) {
    static unsigned char data[131072],readback[131072];
    FILE *in=fopen(src,"rb");
    if(!in) return -1;
    FILE *out=fopen(dst,"wb");
    if(!out) {fclose(in);return -1;}
    size_t n;int ok=1;
    while((n=fread(data,1,sizeof(data),in))) {
        if(fwrite(data,1,n,out)!=n) {ok=0;break;}
        if(tick) tick();
    }
    if(ferror(in) || ftell(in)==0 || fflush(out)) ok=0;
    if(fclose(out)) ok=0;
    if(ok && !fseek(in,0,SEEK_SET) && (out=fopen(dst,"rb"))) {
        while((n=fread(data,1,sizeof(data),in))) {
            if(fread(readback,1,n,out)!=n || memcmp(data,readback,n)) {ok=0;break;}
            if(tick) tick();
        }
        if(ferror(in) || fgetc(out)!=EOF || ferror(out)) ok=0;
        if(fclose(out)) ok=0;
    } else ok=0;
    if(fclose(in)) ok=0;
    return ok?0:-1;
}
static int archive_begin(ArchiveGuard *g,const char *path,void (*tick)(void)) {
    struct stat st;
    if(!*path || strlen(path)>=sizeof(g->live)) return -1;
    strcpy(g->live,path);
    snprintf(g->part,sizeof(g->part),"%s.gta5save.part",path);
    snprintf(g->backup,sizeof(g->backup),"%s.gta5save.bak",path);
    if(!stat(g->part,&st) || errno!=ENOENT) return -1;
    if(archive_copy(path,g->part,tick)) {remove(g->part);return -1;}
    if((remove(g->backup) && errno!=ENOENT) || rename(g->part,g->backup)) {
        remove(g->part);return -1;
    }
    return 0;
}
static int archive_rollback(ArchiveGuard *g) {
    if(rename(g->live,g->part)) return -1;
    if(rename(g->backup,g->live)) {
        rename(g->part,g->live);return -1;
    }
    remove(g->part);
    return 0;
}
