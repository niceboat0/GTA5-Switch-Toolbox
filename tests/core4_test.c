#undef NDEBUG
#define C4_ROOT "sd/"
#define C4_ROM "romfs/patches/core4/"
#include <stdio.h>
#include <string.h>
#include <assert.h>
static const char *fail_rename;
static int test_rename(const char *a,const char *b) {
    if(fail_rename && !strcmp(b,fail_rename)){fail_rename=NULL;return -1;}
    return rename(a,b);
}
#define rename test_rename
#include "../source/core4.h"
#undef rename
static char msg[640];
#define apply(id,undo) c4_change(id,C4_TITLES,undo,msg,sizeof(msg))
int main(void) {
    const Core4File *np=&c4_files[0],*ips=&c4_files[2];
    Core4Paths p=c4_paths(0);
    assert(!C4_MKDIR("sd"));
    assert(c4_default_path()==C4_TITLES);
    assert(apply(2,0)==C4_NEED_NPDM);
    assert(!c4_parents(np->dst));
    assert(!c4_write(p.tmp,"keep",4));
    assert(apply(0,0)==C4_BLOCKED);
    assert(!remove(p.tmp));
    assert(!c4_write(np->dst,"custom",6));
    assert(apply(0,0)==C4_BLOCKED && c4_inspect(0)==C4_CUSTOM);
    assert(!remove(np->dst));
    assert(apply(0,0)==C4_OK && c4_inspect(0)==C4_INSTALLED);
    assert(apply(0,0)==C4_NO_CHANGE && !c4_exists(p.bak));
    assert(!c4_parents(C4_PATCH_DIR "/other/" C4_IPS_NAME));
    assert(!c4_write(C4_PATCH_DIR "/other/" C4_IPS_NAME,"dupe",4));
    assert(apply(2,0)==C4_DUPLICATE && strstr(msg,"other/"));
    assert(!remove(C4_PATCH_DIR "/other/" C4_IPS_NAME));
    assert(apply(2,0)==C4_OK && c4_matches(ips,ips->dst));
    assert(apply(0,1)==C4_HAS_IPS);
    assert(apply(2,1)==C4_OK && !c4_exists(ips->dst));
    assert(apply(0,1)==C4_OK && !c4_exists(np->dst));
    unsigned char data[C4_MAX],check[C4_MAX];
    assert(!c4_read(np->src,data,sizeof(data)) && data[0x443]==3 && data[0x623]==3);
    data[0x443]=data[0x623]=2;
    assert(!c4_write(np->dst,data,sizeof(data)));
    assert(c4_inspect(0)==C4_OLD);
    fail_rename=np->dst;
    assert(apply(0,0)==C4_WRITE_FAILED && c4_inspect(0)==C4_OLD);
    assert(apply(0,0)==C4_OK && c4_exists(p.bak)==1);
    assert(!c4_write(ips->dst,"old",3));
    assert(apply(2,0)==C4_OK && apply(2,1)==C4_OK);
    assert(!c4_read(ips->dst,check,3) && !memcmp(check,"old",3));
    assert(!remove(ips->dst));
    assert(apply(0,1)==C4_OK && !c4_read(np->dst,check,sizeof(check)) && !memcmp(check,data,sizeof(check)));
    assert(!remove(np->dst));
    assert(!c4_parents(c4_files[1].dst) && c4_default_path()==C4_CONTENTS);
    assert(!c4_read("romfs/builtin_mods/megatard/main.npdm",data,sizeof(data)));
    assert(!c4_write(c4_files[1].dst,data,sizeof(data)));
    assert(c4_inspect(1)==C4_MG && apply(0,0)==C4_BLOCKED);
    assert(c4_change(1,1,0,msg,sizeof(msg))==C4_NO_CHANGE);
    assert(c4_change(2,1,0,msg,sizeof(msg))==C4_OK);
    assert(c4_change(2,1,1,msg,sizeof(msg))==C4_OK);
    assert(!remove(c4_files[1].dst));
    assert(c4_change(1,1,0,msg,sizeof(msg))==C4_OK);
    assert(c4_matches(np,c4_files[1].dst));
    assert(c4_change(1,1,1,msg,sizeof(msg))==C4_OK);
    assert(!c4_write(np->dst,data,sizeof(data)) && c4_inspect(0)==C4_MG);
    assert(!remove(np->dst));
    assert(!c4_read(np->src,data,sizeof(data)));
    assert(!c4_write(np->dst,data,sizeof(data)) && c4_inspect(0)==C4_PRESENT);
    assert(apply(0,1)==C4_BLOCKED && !remove(np->dst));
    data[0x443]=data[0x623]=2;
    assert(!c4_write(np->dst,data,sizeof(data)) && apply(0,0)==C4_OK);
    assert(!remove(p.bak) && !c4_write(p.bak,"bad",3));
    assert(apply(0,1)==C4_BLOCKED && c4_matches(np,np->dst));
    /* Use a separate corrupt fixture. */
    assert(!c4_write("sd/invalid.bin","bad",3));
    Core4File bad=*ips;bad.src="sd/invalid.bin";
    assert(!c4_matches(&bad,bad.src) && !c4_exists(ips->dst));
    puts("Core4: both paths, dependency, duplicate IPS, MG, backup, rollback, repeat and tamper checks OK");
    return 0;
}
