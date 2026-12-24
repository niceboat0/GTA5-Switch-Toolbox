#include "../source/nx_convert.h"
#include <assert.h>
#include <stdio.h>
#include <string.h>
#include <sys/stat.h>
#ifdef _WIN32
#include <direct.h>
#define mkdir(path,mode) _mkdir(path)
#endif
static void mk(const char *p){mkdir(p,0777);}
static void put(const char *p,const char *s){FILE *f=fopen(p,"wb");assert(f);fwrite(s,1,strlen(s),f);fclose(f);}
static void put_header(const char *p,const char *slot){unsigned char b[328]={0};memcpy(b+264,slot,strlen(slot));const char *title="Mission 2.3 (31.6%)";for(int j=0;title[j];j++)b[9+2*j]=title[j];FILE *f=fopen(p,"wb");assert(f);assert(fwrite(b,1,sizeof(b),f)==sizeof(b));assert(fclose(f)==0);}
int main(void){
    mk("nx-target-fixture");mk("nx-target-fixture/users");mk("nx-target-fixture/users/1234567890ABCDEF");mk("nx-target-fixture/users/1234567890ABCDEF/545408A7");
    char fallback[640];
    assert(nx_find_profile(fallback,sizeof(fallback))==0&&strstr(fallback,"1234567890ABCDEF"));
    mk("nx-target-fixture/users/0000000000000000");mk("nx-target-fixture/users/0000000000000000/545408A7");
    assert(nx_find_profile(fallback,sizeof(fallback))==0&&strstr(fallback,"1234567890ABCDEF"));
    mk("nx-target-fixture/users/B13EBABEBABEBABE");mk("nx-target-fixture/users/B13EBABEBABEBABE/545408A7");
    mk("nx-target-fixture/export");mk("nx-target-fixture/export/SGTA50000");mk("nx-target-fixture/export/SGTA50000/00000001");mk("nx-target-fixture/export/SGTA50000/00000001/SGTA50000");mk("nx-target-fixture/export/SGTA50000/Headers");mk("nx-target-fixture/export/SGTA50000/Headers/00000001");
    mk("nx-target-fixture/users/B13EBABEBABEBABE/545408A7/00000001");mk("nx-target-fixture/users/B13EBABEBABEBABE/545408A7/00000001/SGTA50000");mk("nx-target-fixture/users/B13EBABEBABEBABE/545408A7/00000001/SGTA50001");mk("nx-target-fixture/users/B13EBABEBABEBABE/545408A7/Headers");mk("nx-target-fixture/users/B13EBABEBABEBABE/545408A7/Headers/00000001");
    mk("nx-target-fixture/users/B13EBABEBABEBABE/545408A7/00000001/SGTA50015");put("nx-target-fixture/users/B13EBABEBABEBABE/545408A7/00000001/SGTA50015/SGTA50015","invalid-slot");
    mk("nx-target-fixture/users/B13EBABEBABEBABE/545408A7/00000001/SGTA50000-copy");put("nx-target-fixture/users/B13EBABEBABEBABE/545408A7/00000001/SGTA50000-copy/SGTA50000-copy","invalid-name");
    put("nx-target-fixture/export/SGTA50000/00000001/SGTA50000/SGTA50000","new-save");put_header("nx-target-fixture/export/SGTA50000/Headers/00000001/SGTA50000.header","SGTA50000");
    put("nx-target-fixture/users/B13EBABEBABEBABE/545408A7/00000001/SGTA50000/SGTA50000","old-save");put_header("nx-target-fixture/users/B13EBABEBABEBABE/545408A7/Headers/00000001/SGTA50000.header","SGTA50000");
    put("nx-target-fixture/users/B13EBABEBABEBABE/545408A7/00000001/SGTA50001/SGTA50001","other-save");put_header("nx-target-fixture/users/B13EBABEBABEBABE/545408A7/Headers/00000001/SGTA50001.header","SGTA50000");
    mk("nx-target-fixture/users/1234567890ABCDEF/545408A7/00000001");mk("nx-target-fixture/users/1234567890ABCDEF/545408A7/00000001/SGTA50000");
    put("nx-target-fixture/users/1234567890ABCDEF/545408A7/00000001/SGTA50000/SGTA50000","fallback-save");
    char profile[640];assert(nx_find_profile(profile,sizeof(profile))==0);assert(strstr(profile,"B13EBABEBABEBABE/545408A7"));
    NxTargetSave slots[15];assert(nx_scan_profile(profile,slots,15)==2);int mismatch=0;for(int i=0;i<2;i++)if(!strcmp(slots[i].slot,"SGTA50001"))mismatch=!slots[i].header_ok;assert(mismatch);
    assert(!strcmp(slots[0].title,"Mission 2.3 (31.6%)")&&!strcmp(slots[0].progress,"31.6%"));
    char msg[1024];
    assert(!nx_repair_profile(profile,"nx-target-fixture/backups",msg,sizeof(msg)));
    assert(nx_scan_profile(profile,slots,15)==2&&slots[1].header_ok&&slots[0].header_ok);
    put_header(slots[1].header_path,"SGTA50000");
    assert(nx_install_slot(profile,"nx-target-fixture/export",0,"nx-target-fixture/backups",msg,sizeof(msg))==0);
    char first_backup[1024];snprintf(first_backup,sizeof(first_backup),"%s",msg);
    char b[32];FILE *f=fopen("nx-target-fixture/users/B13EBABEBABEBABE/545408A7/00000001/SGTA50000/SGTA50000","rb");assert(f);size_t z=fread(b,1,sizeof(b)-1,f);b[z]=0;fclose(f);assert(!strcmp(b,"new-save"));
    unsigned char repaired[328];f=fopen("nx-target-fixture/users/B13EBABEBABEBABE/545408A7/Headers/00000001/SGTA50001.header","rb");assert(f);assert(fread(repaired,1,sizeof(repaired),f)==sizeof(repaired));fclose(f);assert(!memcmp(repaired+264,"SGTA50001",9));
    assert(strstr(first_backup,"nx-target-fixture/backups/"));
    assert(nx_install_slot(profile,"nx-target-fixture/export",0,"nx-target-fixture/backups",msg,sizeof(msg))==0);
    assert(strstr(msg,"nx-target-fixture/backups/"));assert(strcmp(first_backup,msg)!=0);
    puts("B13 profile priority, slot scan, replacement, duplicate header repair and unique backups passed.");return 0;
}
