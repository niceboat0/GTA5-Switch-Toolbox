#include "nx_convert.h"
#define NX_INPUT "sdmc:/switch/gta5save/convert"
#define NX_OUTPUT "sdmc:/switch/gta5save/converted"
#define NX_BACKUPS "sdmc:/switch/gta5save/nx-backups"
static int nx_slot,nx_count,nx_target_found;
static int nx_repairable;
static char nx_target_profile[640];
static struct { char path[640],title[128],progress[24],meta[192];int type; } nx_items[UI_MAX_ROWS];
static NxTargetSave nx_target_slots[15];
static int nx_target_count;
static int nx_slot_exists(int slot) {
    char name[16];snprintf(name,sizeof(name),"SGTA500%02d",slot);
    for(int i=0;i<nx_target_count;i++)
        if(!strcmp(nx_target_slots[i].slot,name))return 1;
    return 0;
}

static void nx_add(const char *path,const char *name,int type) {
    if(nx_count>=UI_MAX_ROWS||strlen(path)>=sizeof(nx_items[0].path))return;
    char title[128],progress[24];nx_source_meta(path,title,sizeof(title),progress,sizeof(progress));
    if(!strcmp(progress,"unknown"))modern_copy(progress,sizeof(progress),TR("未知","unknown"));
    char *date=strstr(title," - ");
    if(date && strlen(date)==20)*date=0;
    char *percent=strstr(title," (");
    if(percent && strstr(percent,"%)"))*percent=0;
    modern_copy(nx_items[nx_count].path,sizeof(nx_items[0].path),path);
    modern_copy(nx_items[nx_count].title,sizeof(nx_items[0].title),strcmp(title,"(untitled)")?title:name);
    modern_copy(nx_items[nx_count].progress,sizeof(nx_items[0].progress),progress);
    snprintf(nx_items[nx_count].meta,sizeof(nx_items[0].meta),TR("%s  ·  进度 %s","%s  ·  progress %s"),name,progress);
    nx_items[nx_count++].type=type;
}
static void nx_refresh_targets(int choose) {
    nx_target_found=nx_find_profile(nx_target_profile,sizeof(nx_target_profile))==0;
    nx_target_count=nx_target_found?nx_scan_profile(nx_target_profile,nx_target_slots,15):0;
    if(nx_target_count<0){nx_target_count=0;nx_target_found=0;}
    nx_repairable=0;
    for(int i=0;i<nx_target_count;i++){
        NxTargetSave *t=&nx_target_slots[i];
        if(t->present && !t->header_ok && nx_slot_name(t->header_name))nx_repairable++;
    }
    if(choose) {
        nx_slot=0;
        while(nx_slot<14 && nx_slot_exists(nx_slot))nx_slot++;
        if(nx_slot_exists(nx_slot))nx_slot=0;

    }
}
static void nx_scan(void) {
    nx_count=0;nx_refresh_targets(1);
    DIR *dir=opendir(NX_INPUT);
    if(dir){struct dirent *ent;while((ent=readdir(dir))&&nx_count<UI_MAX_ROWS){if(ent->d_name[0]=='.')continue;char path[640];struct stat st;
        if(snprintf(path,sizeof(path),NX_INPUT "/%s",ent->d_name)>=(int)sizeof(path))continue;
        if(!stat(path,&st)&&S_ISREG(st.st_mode)&&st.st_size>264&&st.st_size<=NX_LIMIT)nx_add(path,ent->d_name,0);}closedir(dir);}
    for(int i=0;i<g_num_slots;i++)nx_add(g_slots[i].fullpath,g_slots[i].filename,1);
    for(int i=0;i<(int)NUM_PRESETS;i++)nx_add(PRESET_SAVE(i).path,PRESET_SAVE(i).name,2);
}
static void nx_build(void) {
    g_view.subtitle=nx_target_found?TR("转换后自动写入已发现的 gtav-nx 存档目录","Converted saves will be installed into the detected gtav-nx profile"):TR("PC / 旧版 Switch  →  gtav-nx · TU27","PC / legacy Switch  >  gtav-nx · TU27");
    g_view.primary=TR("A  转换并安装","A  Convert & install");
    char note[384];snprintf(note,sizeof(note),TR("目标槽位  SGTA500%02d · %s\n\n%s\n%s\n转换后自动写入目标槽位，并在 /switch/gta5save/nx-backups/ 保留旧文件。","Target   SGTA500%02d · %s\n\n%s\n%s\nThe target slot is installed after conversion. Previous files are backed up under /switch/gta5save/nx-backups/."),nx_slot,nx_slot_exists(nx_slot)?TR("将替换已有存档","replace existing save"):TR("空槽位","empty slot"),nx_target_found?nx_target_profile:TR("没有发现 gtav-nx 存档目录","No gtav-nx profile detected"),TR("会检查并修复指向重复槽位的旧 header。","Stale headers that point to another slot are checked and corrected."));
    if(!nx_target_found){
        g_view.primary=TR("A  仅转换导出","A  Export only");
        modern_copy(note,sizeof(note),TR("没有找到唯一可用的用户目录。请先运行 gtav-nx 并保存一次，退出游戏后重新扫描。当前仅可导出。","No unique profile found. Save once in gtav-nx, exit and rescan. Export only is available."));
    }
    for(int i=0;i<nx_count;i++){int type=nx_items[i].type;const char *badge=type==2?TR("内置","Bundled"):type?TR("旧版","Legacy"):TR("外部","SD");modern_row(nx_items[i].title,nx_items[i].meta,badge,note,nx_target_found?U_NX_EXPORT:U_NX_EXPORT_ONLY,i,UI_ACCENT,0);}
    modern_button(TR("转换并安装","Convert & install"),UI_RUN_ROW,0,!nx_count||!nx_target_found,0);modern_button(TR("仅转换导出","Export only"),U_NX_EXPORT_ONLY,0,!nx_count,0);
    modern_button(TR("上一槽位","Previous slot"),U_NX_SLOT,-1,0,0);modern_button(TR("下一槽位","Next slot"),U_NX_SLOT,1,0,0);if(nx_repairable)modern_button(TR("修复错位档名","Repair names"),U_NX_REPAIR,0,0,0);
    else modern_button(TR("重新扫描","Rescan"),U_NX_SCAN,0,0,0);
    modern_button(TR("查看 gtav-nx 存档","View gtav-nx saves"),U_NX_VIEW,0,!nx_target_found,0);
    snprintf(g_ui_summary,sizeof(g_ui_summary),TR("目标槽位  SGTA500%02d  |  gtav-nx 存档 %s  |  %d 个可用源","Target SGTA500%02d  |  gtav-nx saves %s  |  %d sources"),nx_slot,nx_target_found?TR("已发现","detected"):TR("未发现","not found"),nx_count);g_view.status=g_ui_summary;
}
static void nx_view_targets(void) {
    char body[8192];size_t n=0;n+=(size_t)snprintf(body+n,sizeof(body)-n,"%s\n%s\n\n",TR("gtav-nx 存档查看","gtav-nx save viewer"),nx_target_profile);
    if(!nx_target_count)snprintf(body+n,sizeof(body)-n,"%s",TR("没有可读的存档槽位。","No readable save slots."));
    for(int i=0;i<nx_target_count&&n<sizeof(body)-256;i++)n+=(size_t)snprintf(body+n,sizeof(body)-n,"%s  |  %s  |  %s  |  %lld KB  |  %s%s%s\n",nx_target_slots[i].slot,nx_target_slots[i].title,nx_target_slots[i].progress,nx_target_slots[i].size/1024,!nx_target_slots[i].present?TR("缺少正文","Missing body"):nx_target_slots[i].header_ok?TR("header 正常","header OK"):TR("档名不符或缺少头文件","Missing or mismatched header"),nx_target_slots[i].header_name[0]?" · ":"",nx_target_slots[i].header_name);
    modern_report(TR("gtav-nx 存档查看","gtav-nx save viewer"),body);
}
static void nx_action(UiEvent e,int confirmed) {
    if(e.action==U_NX_SCAN){modern_scan_saves();nx_scan();g_ui.selected=0;return;}
    if(e.action==U_NX_SLOT){nx_slot=(nx_slot+15+e.param)%15;return;}
    if(e.action==U_NX_VIEW){nx_refresh_targets(0);nx_view_targets();return;}
    if(e.action==U_NX_EXPORT_ONLY && !confirmed)e.param=g_ui.selected;
    if(e.action==U_NX_REPAIR){
        if(!confirmed){
            modern_dialog(1,TR("修复错位档名？","Repair slot names?"),TR("请先完全退出 gtav-nx。将备份并修正已有正文对应的错位头文件，保留存档正文。","Exit gtav-nx first. Back up and correct mismatched headers without replacing saves."),e);
            return;
        }
        char result[1024];
        int failed=nx_repair_profile(nx_target_profile,NX_BACKUPS,result,sizeof(result));
        fsdevCommitDevice("sdmc");nx_refresh_targets(0);
        modern_report(failed?TR("修复未完成","Repair incomplete"):TR("修复完成","Repair complete"),result);return;
    }
    if(e.param<0||e.param>=nx_count)return;
    int install=e.action==U_NX_EXPORT;char report[2048];
    char active[640];
    if(install&&(!nx_target_found||nx_find_profile(active,sizeof(active))!=0||strcmp(active,nx_target_profile))){nx_target_found=0;modern_report(TR("没有找到 gtav-nx 存档目录","gtav-nx save directory not found"),TR("转换并安装已停止。可选择「仅转换导出」，结果会保存在 /switch/gta5save/converted/。","Install was stopped. Choose Export only to save the converted files under /switch/gta5save/converted/ instead."));return;}
    if(!confirmed){
        snprintf(report,sizeof(report),"%s  /  %s\nSGTA500%02d   %s\n%s\n%s",nx_items[e.param].title,nx_items[e.param].meta,nx_slot,
            !install?TR("仅导出","Export only"):nx_slot_exists(nx_slot)?TR("备份并替换已有槽位","Back up and replace occupied slot"):TR("新增存档","New save"),
            install?nx_target_profile:NX_OUTPUT,
            install?TR("先退出游戏。将备份并修正其他槽位的错位档名。","Exit game first. Other mismatched slot headers will be backed up and corrected."):TR("不会写入游戏目录。","Game files stay unchanged."));
        modern_dialog(1,install?TR("转换并安装到 gtav-nx？","Convert and install to gtav-nx?"):TR("仅转换存档？","Convert save only?"),report,e);return;
    }
    dlc_prog_begin(TR("正在转换存档","Converting save"),nx_items[e.param].title);dlc_prog_set("gtav-nx / TU27",TR("正在生成并校验文件","Building and verifying files"),-1);dlc_prog_frame();mkdir("sdmc:/switch/gta5save",0777);
    int rc=nx_export_replace(nx_items[e.param].path,NX_OUTPUT,nx_slot,report,sizeof(report));
    if(!rc){fsdevCommitDevice("sdmc");if(install){char installed[2048];rc=nx_install_slot(nx_target_profile,NX_OUTPUT,nx_slot,NX_BACKUPS,installed,sizeof(installed));fsdevCommitDevice("sdmc");strncat(report,"\n",sizeof(report)-strlen(report)-1);strncat(report,installed,sizeof(report)-strlen(report)-1);}}
    if(install)nx_refresh_targets(!rc);
    dlc_prog_end();modern_report(rc?TR("转换或安装失败","Conversion or install failed"):install?TR("已转换并安装","Converted and installed"):TR("已转换并导出","Converted and exported"),report);
}
