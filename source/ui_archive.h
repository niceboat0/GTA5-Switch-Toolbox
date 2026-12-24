#include "archive_guard.h"
#ifdef __SWITCH__
#include "mg_runtime.h"
#endif

static int protected_action(UiEvent e) {
    int script=e.action>=U_MOD_INSTALL && e.action<=U_SCRIPT_REMOVE;
    int dlc=e.action>=U_DLC_TOGGLE && e.action<=U_DLC_HD;
    int pack=e.action==U_DLC_CONVERT || e.action==U_DLC_HD;
    int perf=e.action==U_PERF_WRITE || e.action==U_PERF_RESTORE;
    if(!script && !dlc && !perf) return 0;
    char path[768],report[1536],imported[768]={0};
    ArchiveGuard guard;
    if(script) modern_copy(path,sizeof(path),GC_SCRIPT_UPDATE2);
    else if(pack) {
        if(g_dlc_sel<0 || g_dlc_sel>=g_dlc_count) return 1;
        snprintf(path,sizeof(path),"%s/%s/dlc.rpf",DLC_DLCPACKS,g_dlc_items[g_dlc_sel].name);
    } else {
        if(dlc && g_gc_dirty) {
            modern_report("update.rpf",TR("请先保存待写入的性能参数。","Save pending performance settings first."));return 1;
        }
        if(dlc && !g_dlc_xml_loaded && dlc_load_dlclist()!=GC_OK) return 1;
        if(!g_gc_opened || !g_gc_rpf.fp || fflush(g_gc_rpf.fp)) {
            modern_report("update.rpf",TR("无法准备写入","Cannot prepare archive"));return 1;
        }
        modern_copy(path,sizeof(path),g_gc_rpf.path);
    }
    if(e.action==U_DLC_IMPORT) {
        if(e.param<0 || e.param>=g_dlc_src_count) return 1;
        snprintf(imported,sizeof(imported),"%s/%s",DLC_DLCPACKS,g_dlc_src[e.param].name);
        struct stat st;
        if(!stat(imported,&st) || errno!=ENOENT) {
            modern_report(TR("目标已存在或不可用","Destination exists or unavailable"),imported);return 1;
        }
    }
    dlc_prog_begin(TR("正在备份并校验","Creating verified backup"),path);
    int rc=archive_begin(&guard,path,dlc_prog_frame);
    dlc_prog_end();
    if(rc) {
        modern_report(TR("备份失败，已取消写入","Backup failed, write cancelled"),path);return 1;
    }
#ifdef __SWITCH__
    MgInstall mg={0};
    const GcBuiltinMod *mod=e.action==U_MOD_INSTALL?gc_script_builtin(e.param):NULL;
    if(mod && !strcmp(mod->id,"megatard") && mg_prepare(&mg,report,sizeof(report))){
        modern_report(TR("未写入菜单","Menu not installed"),report);return 1;
    }
#endif
    if(script) g_dlc_msg_ok=0;
    switch(e.action) {
    case U_MOD_INSTALL: case U_MOD_RESTORE:
        g_mod_pending_kind=e.action==U_MOD_INSTALL;g_mod_pending_idx=e.param;script_mgr_apply();break;
    case U_SCRIPT_INSTALL:g_script_sel=e.param;script_install_selected();break;
    case U_SCRIPT_REMOVE:script_uninstall_selected();break;
    case U_DLC_TOGGLE:g_dlc_sel=e.param;rc=dlc_toggle_selected();break;
    case U_DLC_IMPORT:g_dlc_src_sel=e.param;rc=dlc_import_selected();break;
    case U_DLC_DELETE:rc=dlc_delete_selected();if(!rc) {g_dlc_confirm=0;rc=dlc_do_delete();}break;
    case U_DLC_CONVERT:rc=dlc_convert_selected();break;
    case U_DLC_HD:rc=dlc_hide_hd_selected();if(rc>0) rc=0;break;
    case U_PERF_RESTORE:rc=gc_restore_original();if(!rc) rc=gc_write_to_rpf();break;
    case U_PERF_WRITE:rc=gc_write_to_rpf();break;
    default:return 1;
    }
    if(script) rc=!g_dlc_msg_ok;
    if(!rc) {
        if(dlc && e.action!=U_DLC_TOGGLE) modern_dlc_request(g_ui.section,1);
        return 1;
    }
    snprintf(report,sizeof(report),"%s\n%s",perf?g_gc_msg:g_dlc_msg,guard.backup);
    if(!script && !pack && g_gc_opened) {gc_rpf_close(&g_gc_rpf);g_gc_opened=0;}
    int failed=archive_rollback(&guard);
#ifdef __SWITCH__
    if(mg_restore(&mg)){failed=1;strncat(report,"\nCheck .mg11 backups",sizeof(report)-strlen(report)-1);}
#endif
    if(!failed && imported[0] && dlc_dir_exists(imported)) {
        char partial[820];
        snprintf(partial,sizeof(partial),"%s.gta5save.partial",imported);
        if(rename(imported,partial)) strncat(report,"\nCheck dlcpacks",sizeof(report)-strlen(report)-1);
    }
    if(script) script_verify_installed();
    else if(!pack) {
        g_dlc_xml_loaded=0;g_dlc_dirty=0;modern_dlc_invalidate();
        if(!failed) {gc_reload_from_disk();if(dlc && !dlc_load_dlclist()) dlc_refresh_registered();}
    }
    modern_report(failed?TR("回滚失败，请检查备份","Rollback failed, check backup"):TR("操作失败，已还原资源包","Operation failed, archive restored"),report);
    return 1;
}
