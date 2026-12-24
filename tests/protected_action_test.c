/* Host-side contract test for protected_action(). No Switch runtime is used. */
#ifndef _WIN32
#define _POSIX_C_SOURCE 200809L
#include <unistd.h>
#endif
#include <assert.h>
#include <stdarg.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>
#include <errno.h>
#ifdef _WIN32
#include <direct.h>
#define mkdir(path,mode) _mkdir(path)
#define rmdir _rmdir
#endif

enum { U_MOD_INSTALL=1000,U_MOD_RESTORE,U_SCRIPT_INSTALL,U_SCRIPT_REMOVE,
 U_DLC_TOGGLE,U_DLC_IMPORT,U_DLC_DELETE,U_DLC_CONVERT,U_DLC_HD,
 U_PERF_WRITE,U_PERF_RESTORE };
typedef struct { int action,param; } UiEvent;
typedef struct { char name[64]; } DlcFixture;
typedef struct { FILE *fp; const char *path; } FakeRpf;
typedef struct { int section; } FakeUi;
static DlcFixture g_dlc_items[1]={{"pack"}},g_dlc_src[1]={{"pack"}};
#define GC_OK 0
static int g_mod_pending_kind,g_mod_pending_idx,g_script_sel,g_dlc_src_sel,g_dlc_dirty;
static int g_dlc_sel,g_dlc_count=1,g_dlc_src_count=1,g_dlc_xml_loaded=1,g_gc_dirty;
static int g_dlc_msg_ok,g_gc_opened,closed_count,action_calls,refresh_calls,reload_calls,rollback_reports;
static int g_dlc_confirm;
static const char *action_result="ok";
static char g_dlc_msg[128],g_gc_msg[128],last_title[128],last_body[1024];
static FakeRpf g_gc_rpf;
static FakeUi g_ui={0};
#define GC_SCRIPT_UPDATE2 "protected-update2.rpf"
#define DLC_DLCPACKS "protected-dlcpacks"
#define TR(zh,en) (en)
static void modern_copy(char *out,size_t cap,const char *s) {snprintf(out,cap,"%s",s);}
static void modern_report(const char *title,const char *body) {
    snprintf(last_title,sizeof(last_title),"%s",title);snprintf(last_body,sizeof(last_body),"%s",body);
    if(strstr(title,"Rollback failed"))rollback_reports++;
}
static int dlc_load_dlclist(void) {return 0;}
static void gc_rpf_close(FakeRpf *r) {if(r->fp)fclose(r->fp);r->fp=NULL;closed_count++;}
static void dlc_prog_begin(const char *a,const char *b){(void)a;(void)b;}
static void dlc_prog_frame(void){}
static void dlc_prog_end(void){}
static void modern_dlc_request(int a,int b){(void)a;(void)b;refresh_calls++;}
static void modern_dlc_invalidate(void){}
static int dlc_dir_exists(const char *p){struct stat s;return !stat(p,&s);}
static void script_verify_installed(void){}
static void gc_reload_from_disk(void){reload_calls++;}
static void dlc_refresh_registered(void){}
static void set_fail(char *msg) {action_result="fail";g_dlc_msg_ok=0;snprintf(msg,128,"simulated write failure");}
static void script_mgr_apply(void){action_calls++;if(!strcmp(action_result,"write-script")){FILE *f=fopen(GC_SCRIPT_UPDATE2,"r+b");assert(f);fputs("damaged",f);fclose(f);set_fail(g_dlc_msg);}else g_dlc_msg_ok=1;}
static void script_install_selected(void){script_mgr_apply();}
static void script_uninstall_selected(void){script_mgr_apply();}
static int dlc_toggle_selected(void){action_calls++;return strcmp(action_result,"write-rpf")?0:-1;}
static int dlc_import_selected(void){action_calls++;return 0;}
static int dlc_delete_selected(void){g_dlc_confirm=1;return 0;}
static int dlc_do_delete(void){action_calls++;return 0;}
static int dlc_convert_selected(void){action_calls++;if(!strcmp(action_result,"pack-fail")){FILE *f=fopen("protected-dlcpacks/pack/dlc.rpf","r+b");assert(f);fputs("damaged",f);fclose(f);set_fail(g_dlc_msg);return -1;}return 0;}
static int dlc_hide_hd_selected(void){action_calls++;return strcmp(action_result,"write-rpf")?1:-1;}
static int gc_restore_original(void){return 0;}
static int gc_write_to_rpf(void){action_calls++;if(!strcmp(action_result,"write-rpf") || !strcmp(action_result,"write-rpf-perf")){fputs("damaged",g_gc_rpf.fp);fflush(g_gc_rpf.fp);set_fail(g_gc_msg);return -5;}return 0;}
#include "../source/ui_archive.h"

static void seed(const char *path,const char *text) {FILE *f=fopen(path,"wb");assert(f);fputs(text,f);assert(!fclose(f));}
static void expect_file(const char *path,const char *text) {
    char got[64]={0};FILE *f=fopen(path,"rb");assert(f);assert(fread(got,1,sizeof(got)-1,f)==strlen(text));
    assert(!strcmp(got,text));assert(fgetc(f)==EOF);fclose(f);
}
static void open_live(void){g_gc_opened=1;g_gc_rpf.fp=fopen(g_gc_rpf.path,"r+b");assert(g_gc_rpf.fp);}
int main(void) {
    mkdir(DLC_DLCPACKS,0777);mkdir(DLC_DLCPACKS "/pack",0777);
    seed("protected-dlcpacks/pack/dlc.rpf","dlc-original");
    seed("protected-update2.rpf","script-original");
    seed("protected-update.rpf","perf-original");g_gc_rpf.path="protected-update.rpf";

    action_result="ok";open_live();assert(protected_action((UiEvent){U_PERF_WRITE,0})==1);
    assert(action_calls==1 && !closed_count && fclose(g_gc_rpf.fp)==0);g_gc_rpf.fp=NULL;
    expect_file("protected-update.rpf.gta5save.bak","perf-original");

    action_result="write-rpf-perf";open_live();assert(protected_action((UiEvent){U_PERF_WRITE,0})==1);
    assert(closed_count==1 && !g_gc_rpf.fp && reload_calls==1 && !rollback_reports);
    expect_file(g_gc_rpf.path,"perf-original");assert(!dlc_dir_exists("protected-update.rpf.gta5save.part"));
    assert(!dlc_dir_exists("protected-update.rpf.gta5save.bak"));

    action_result="write-script";assert(protected_action((UiEvent){U_SCRIPT_INSTALL,0})==1);
    assert(strstr(last_title,"restored") && !rollback_reports);
    expect_file(GC_SCRIPT_UPDATE2,"script-original");assert(!dlc_dir_exists("protected-update2.rpf.gta5save.bak"));

    action_result="pack-fail";assert(protected_action((UiEvent){U_DLC_CONVERT,0})==1);
    assert(strstr(last_title,"restored"));expect_file("protected-dlcpacks/pack/dlc.rpf","dlc-original");
    assert(!dlc_dir_exists("protected-dlcpacks/pack/dlc.rpf.gta5save.bak"));

    remove("protected-dlcpacks/pack/dlc.rpf");assert(!rmdir("protected-dlcpacks/pack"));assert(!rmdir(DLC_DLCPACKS));
    remove("protected-update.rpf");remove("protected-update2.rpf");
    puts("Protected actions: backup, dispatch, failure rollback and cleanup passed on host.");
    return 0;
}
