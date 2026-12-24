#define MG_ROOT "sandbox/"
#define MG_SOURCE "romfs/builtin_mods/megatard/"
#include "../source/mg_runtime.h"
#include <assert.h>
static void write_old(const char *path){
    FILE *f=fopen(path,"wb");assert(f);assert(fputs("old",f)>=0);assert(!fclose(f));
}
int main(void){
    MgInstall t;char msg[512];
    assert(!MG_MKDIR("sandbox"));assert(!MG_MKDIR("sandbox/switch"));assert(!MG_MKDIR("sandbox/atmosphere"));
    assert(!MG_MKDIR("sandbox/atmosphere/contents"));assert(!MG_MKDIR("sandbox/atmosphere/contents/0100b00b51230000"));
    assert(!mg_prepare(&t,msg,sizeof(msg)));
    for(int i=0;i<3;i++)assert(mg_equal(mg_src[i],mg_dst[i]));
    assert(!mg_restore(&t));
    write_old(mg_dst[0]);write_old(mg_dst[1]);write_old(mg_dst[2]);write_old(MG_HOOK "runtime.ini");
    assert(mg_prepare(&t,msg,sizeof(msg)) && mg_equal(mg_dst[0],MG_HOOK "runtime.ini"));
    assert(!remove(mg_dst[0]));
    write_old(MG_HOOK "bindings/ragemenu.snb.mg11.part");
    assert(mg_prepare(&t,msg,sizeof(msg)) && mg_equal(mg_dst[1],MG_HOOK "runtime.ini"));
    assert(!remove(MG_HOOK "bindings/ragemenu.snb.mg11.part"));
    assert(!mg_prepare(&t,msg,sizeof(msg)));assert(mg_equal(t.bak[1],MG_HOOK "runtime.ini"));
    assert(mg_equal(t.bak[2],MG_HOOK "runtime.ini"));
    MgInstall second;assert(!mg_prepare(&second,msg,sizeof(msg)));
    for(int i=0;i<3;i++)assert(!second.changed[i]);
    assert(!mg_restore(&t));assert(mg_equal(mg_dst[2],MG_HOOK "runtime.ini"));
    puts("MG 1.1 new install, NPDM conflict, staged rollback, upgrade, settings and repeat OK");
}
