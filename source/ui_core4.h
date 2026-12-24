#pragma once
#include "core4.h"

static int c4_npdm;
static Core4State c4_status[3],c4_confirmed_state;
static void modern_core4_scan(int choose) {
    if(choose)c4_npdm=c4_default_path();
    for(int i=0;i<3;i++)c4_status[i]=c4_inspect(i);
}
static const char *c4_label(Core4State state) {
    switch(state) {
    case C4_EMPTY:return TR("未安装","Missing");
    case C4_OLD:return TR("可更新","Update");
    case C4_INSTALLED:return TR("已安装","Installed");
    case C4_PRESENT:return TR("已有同版","Same file");
    case C4_MG:return TR("菜单已含四核","MG • 4 cores");
    case C4_CUSTOM:return TR("自定义文件","Custom file");
    case C4_PENDING:return TR("需检查备份","Check backup");
    default:return TR("无法读取","Read error");
    }
}
static const char *c4_path_name(void) {
    return c4_npdm==C4_CONTENTS?"contents":"titles";
}
static void modern_core4_build(void) {
    g_view.subtitle=TR("先确认目录和四核配置，再按需安装调度器。请先完全退出游戏。","Close GTA, check the folder and core settings, then optionally install the scheduler.");
    g_view.primary=TR("A  查看并确认操作","A  Review action");
    for(int i=0;i<2;i++) {
        int id=i?C4_IPS:c4_npdm;
        Core4State state=c4_status[id];
        const char *note=i?
            TR("允许两个调度线程使用核 1、2、3。仅适用于下方 Build ID。请先移走其他目录的同版调度补丁。","Allows both schedulers to use cores 1, 2 and 3. Check the build ID below and remove duplicate scheduler patches first."):
            TR("将最大核心编号从 2 改为 3。已有 MEGATARD v1.1 配置时保留其 SD 权限，可直接选择调度器。","Raises the maximum core index from 2 to 3. MEGATARD v1.1 already allows core 4 and keeps its SD permissions.");
        if(state==C4_INSTALLED)note=TR("按 A 可撤销本工具的安装。已有备份时恢复原件。请先撤销调度器，再撤销四核配置。","Press A to undo this install and restore any previous file. Undo the scheduler first.");
        if(state==C4_CUSTOM)note=TR("发现其他版本的 main.npdm。为保留自定义权限，工具不会覆盖它。","A different main.npdm may carry custom permissions. This file is protected.");
        if(state==C4_PENDING)note=TR("检测到中断或文件变化。请检查目标旁的 .core4.bak、.core4.part 和 .core4.sha256。","Check the adjacent .core4.bak, .core4.part and .core4.sha256 files before continuing.");
        modern_row(i?TR("调度器掩码（可选）","Scheduler mask (optional)"):TR("启用第 4 核（必需）","Enable core 4 (required)"),
            i?"IPS32  /  29 B  /  atmosphere/exefs_patches/core4/":c4_files[id].dst,
            c4_label(state),note,state==C4_INSTALLED?U_CORE4_REMOVE:U_CORE4_INSTALL,id,
            c4_active(state)?UI_ACCENT:state>=C4_CUSTOM?UI_ERROR:UI_WARN,0);
    }
    modern_row(TR("切换 NPDM 目录","Switch NPDM folder"),TR("新版 Atmosphère 用 contents，旧版用 titles","Use contents on current Atmosphère and titles on legacy versions"),
        c4_path_name(),TR("按 A 只切换目标目录。请确认上方完整路径后再安装。切换目录不会移动文件。","A switches the target only. No files are moved. Check the full path above before installing."),
        U_CORE4_PATH,0,UI_ACCENT,0);
    modern_row(TR("检查补丁文件","Check patch files"),TR("核对两个目录、内置文件和其他同名 IPS","Check both folders, bundled files and duplicate IPS files"),
        TR("只读","Read only"),TR("状态仅表示文件匹配。无法从 SD 卡确认游戏实际使用的核心。","File checks cannot verify the running game's core usage."),U_CORE4_CHECK,0,UI_ACCENT,0);
    int sel=g_ui.selected;
    int undo=sel>=0 && sel<2 && g_view.rows[sel].event.action==U_CORE4_REMOVE;
    modern_button(undo?TR("撤销所选","Undo selected"):TR("执行所选","Run selected"),UI_RUN_ROW,0,0,undo);
    modern_button(TR("切换目录","Switch folder"),U_CORE4_PATH,0,0,0);
    modern_button(TR("检查补丁","Check files"),U_CORE4_CHECK,0,0,0);
    g_view.status="IPS32  /  Build ID  680ae3362fdd13a93848465cf1865e108c89ce09";
    g_view.status_tone=UI_MUTED;
}
static void modern_core4_execute(UiEvent e,int confirmed) {
    char body[2048],path[640];
    if(e.action==U_CORE4_PATH) {
        c4_npdm=1-c4_npdm;
        modern_core4_scan(0);
        return;
    }
    if(e.action==U_CORE4_CHECK) {
        modern_core4_scan(0);
        int other=c4_other_ips(path,sizeof(path));
        int ok=c4_matches(&c4_files[0],c4_files[0].src) && c4_matches(&c4_files[2],c4_files[2].src);
        snprintf(body,sizeof(body),"%s  %s\n%s  %s\ntitles  /  %s\ncontents  /  %s\nIPS32  /  %s\n%s\n%s\n%s",
            TR("当前目录","Selected folder"),c4_path_name(),TR("内置文件 SHA-256","Bundled SHA-256"),ok?"OK":TR("校验失败","Failed"),
            c4_label(c4_status[0]),c4_label(c4_status[1]),c4_label(c4_status[2]),c4_files[2].dst,
            other>0?TR("其他目录有同名 IPS","Same IPS name in another folder"):other<0?TR("无法检查目录","Folder scan failed"):TR("其他目录未发现同名 IPS","No other same-name IPS found"),
            other?path:TR("请核对游戏 Build ID。文件匹配无法证明实机已启用。","Check the game build ID. Matching files do not verify runtime use."));
        modern_report(TR("四核补丁检查","4-core file check"),body);
        return;
    }
    int id=e.param,undo=e.action==U_CORE4_REMOVE;
    if(id!=C4_IPS && id!=c4_npdm)return;
    const Core4File *file=&c4_files[id];
    if(!confirmed) {
        modern_core4_scan(0);
        Core4State state=c4_status[id];
        if(state==C4_PRESENT || state==C4_MG) {
            modern_report(c4_label(state),state==C4_MG?
                TR("MEGATARD v1.1 已允许第 4 核。保留菜单的 SD 权限，可继续选择调度器。","MEGATARD v1.1 already allows core 4. SD permissions are preserved. You can select the scheduler."):
                TR("已有相同文件，保持原样。仅可撤销本工具安装的文件。","Identical file left in place. Only installs managed by this tool can be undone here."));
            return;
        }
        if(undo!=(state==C4_INSTALLED) || state>=C4_CUSTOM) {
            snprintf(body,sizeof(body),"%s\n%s\n%s",file->dst,c4_label(state),TR("已停止。请检查现有配置与备份。","Stopped. Check existing settings and backups."));
            modern_report(TR("请检查目标","Check target"),body);return;
        }
        if(!undo && id==C4_IPS && !c4_active(c4_status[c4_npdm])) {
            modern_report(TR("需要四核配置","4-core NPDM required"),TR("请先确认目录并安装「启用第 4 核」，或选择已装 MEGATARD v1.1 的目录。","Select the folder with MEGATARD v1.1 or install the required NPDM first."));return;
        }
        if(!undo && id!=C4_IPS && c4_active(c4_status[1-id])) {
            modern_report(TR("另一目录已有四核配置","Other folder already has a 4-core NPDM"),c4_files[1-id].dst);return;
        }
        Core4Paths p=c4_paths(id);
        const char *effect=undo?(c4_exists(p.bak)==1?
            TR("校验备份后恢复原文件。","Restore the verified previous file."):TR("安装前没有此文件，将移除本工具写入的副本。","No previous file. Remove the copy installed by this tool.")):
            state==C4_OLD?TR("先将原件保存为同目录的 .core4.bak，再安装新文件。","Back up the existing file as .core4.bak before replacing it."):
            TR("将创建新文件并回读校验。","Create a new file and verify it on disk.");
        snprintf(body,sizeof(body),"%s\n%s\n\n%s\n%s\n%s",id==C4_IPS?"IPS32 / 29 B":"main.npdm / 1,604 B",file->dst,effect,
            id==C4_IPS?TR("仅用于 Build ID 680ae3362fdd13a93848465cf1865e108c89ce09，请移走重复补丁。","Build ID 680ae3362fdd13a93848465cf1865e108c89ce09 only. Remove duplicates."):
            TR("新版 Atmosphère 用 contents，旧版用 titles。","Use contents for current Atmosphère or titles for legacy setups."),
            TR("请先完全退出 GTA，完成后重新启动游戏。","Close GTA completely first. Relaunch after the change."));
        c4_confirmed_state=state;
        modern_dialog(1,undo?TR("撤销所选补丁？","Undo selected patch?"):TR("安装所选补丁？","Install selected patch?"),body,e);
        return;
    }
    if(c4_inspect(id)!=c4_confirmed_state) {
        modern_core4_scan(0);
        modern_report(TR("文件状态已改变","Target changed"),TR("已取消操作，请重新检查目标文件。","Operation cancelled. Check the target again."));
        return;
    }
    Core4Result rc=c4_change(id,c4_npdm,undo,path,sizeof(path));
    modern_core4_scan(0);
    const char *msg;
    switch(rc) {
    case C4_OK:msg=TR("请重新启动游戏。","Relaunch the game.");break;
    case C4_NO_CHANGE:msg=TR("已有四核配置或同版补丁。","Compatible file already present.");break;
    case C4_HAS_IPS:msg=TR("请先撤销或检查调度器 IPS，再撤销四核配置。","Undo or check the scheduler IPS before removing the NPDM.");break;
    case C4_NEED_NPDM:msg=TR("请先启用第 4 核。","Enable core 4 first.");break;
    case C4_DUPLICATE:msg=TR("其他目录有同名 IPS，请先核对并移走重复的调度补丁。","Found another IPS with this build ID. Review it and move duplicates out first.");break;
    case C4_BAD_SOURCE:msg=TR("内置文件校验失败，请重新复制 NRO。","Bundled file failed verification. Recopy the NRO.");break;
    case C4_WRITE_FAILED:msg=TR("写入失败，请检查 SD 卡空间和权限。","Write failed. Check SD card space and permissions.");break;
    case C4_RECOVER:msg=TR("请勿启动游戏。先检查同目录的 .core4.bak、.core4.part 和 .core4.sha256。","Do not launch GTA yet. Check .core4.bak, .core4.part and .core4.sha256 beside the target.");break;
    default:msg=TR("目录或文件状态异常，请检查两个目录和备份。","Check both folders, current files and backups.");break;
    }
    snprintf(body,sizeof(body),"%s\n\n%s",msg,path);
    modern_report(rc==C4_OK?(undo?TR("已撤销补丁","Patch removed"):TR("补丁已安装并校验","Patch installed and verified")):TR("操作未执行或未完成","Change skipped or incomplete"),body);
}
