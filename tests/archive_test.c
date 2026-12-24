#include "../source/archive_guard.h"
#include <assert.h>
static int ticks;
static void tick(void){ticks++;}
int main(void){
    ArchiveGuard g;
    const char *name="guard-fixture.tmp";
    assert(archive_begin(&g,name,tick)!=0);
    FILE *f=fopen(name,"wb");assert(f);
    for(int i=0;i<350000;i++) assert(fputc(i%251,f)!=EOF);
    assert(!fclose(f));
    assert(!archive_begin(&g,name,tick) && ticks==6);
    f=fopen(g.part,"wb");assert(f);fclose(f);
    assert(archive_begin(&g,name,tick)!=0);
    assert(!remove(g.part));
    f=fopen(name,"wb");assert(f);fputs("partial",f);fclose(f);
    assert(!archive_rollback(&g));
    f=fopen(name,"rb");assert(f);
    for(int i=0;i<350000;i++) assert(fgetc(f)==i%251);
    assert(fgetc(f)==EOF);fclose(f);
    assert(!remove(name));
    puts("Verified copy, interrupted staging lock and rollback passed.");
}
