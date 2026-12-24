"""Render the actual C presentation module with sample data and a local font.

cc -shared -fPIC source/ui.c -o build/ui-preview.so
python tools/preview_ui.py --library build/ui-preview.so --out build/previews

On Windows use a C compiler to produce build/ui-preview.dll instead.
Requires Pillow. These are preview fixtures, not a live Switch device capture.
"""
import argparse
import ctypes as c
from pathlib import Path
from PIL import Image, ImageDraw, ImageFont

class Event(c.Structure):
    _fields_=[('action',c.c_int),('param',c.c_int)]
class Row(c.Structure):
    _fields_=[('title',c.c_char*128),('subtitle',c.c_char*192),('badge',c.c_char*48),('note',c.c_char*384),('tone',c.c_uint32),('event',Event),('disabled',c.c_int)]
class Button(c.Structure):
    _fields_=[('label',c.c_char_p),('event',Event),('disabled',c.c_int),('danger',c.c_int)]
class View(c.Structure):
    _fields_=[(x,c.c_int) for x in ['page','section','row_count','button_count','section_count','en','dirty']]+[
        ('title',c.c_char_p),('subtitle',c.c_char_p),('sections',c.c_char_p*4),('primary',c.c_char_p),
        ('empty_title',c.c_char_p),('empty_body',c.c_char_p),('empty_path',c.c_char_p),('status',c.c_char_p),('status_tone',c.c_uint32),
        ('rows',Row*256),('buttons',Button*6),('dialog',c.c_int),('dialog_title',c.c_char_p),('dialog_body',c.c_char_p),('dialog_confirm',c.c_char_p),('dialog_scroll',c.c_int),('dialog_max_scroll',c.c_int)]
class State(c.Structure):
    _fields_=[(x,c.c_int) for x in ['page','section','selected','scroll','focus','button','topbar']]
Rect=c.CFUNCTYPE(None,c.c_void_p,c.c_int,c.c_int,c.c_int,c.c_int,c.c_uint32)
Text=c.CFUNCTYPE(None,c.c_void_p,c.c_int,c.c_int,c.c_int,c.c_char_p,c.c_uint32)
Measure=c.CFUNCTYPE(c.c_int,c.c_void_p,c.c_char_p,c.c_int)
Hit=c.CFUNCTYPE(None,c.c_void_p,c.c_int,c.c_int,c.c_int,c.c_int,Event)
class Canvas(c.Structure):
    _fields_=[('ctx',c.c_void_p),('rect',Rect),('text',Text),('measure',Measure),('hit',Hit)]

def u(s): return s.encode('utf-8')
def rgb(v): return (v&255,(v>>8)&255,(v>>16)&255)
def row(v,title,sub,badge,note=''):
    r=v.rows[v.row_count];v.row_count+=1
    r.title=u(title);r.subtitle=u(sub);r.badge=u(badge);r.note=u(note or sub);r.tone=0xffdd531f
def buttons(v,labels):
    v.button_count=len(labels)
    for i,t in enumerate(labels): v.buttons[i]=Button(u(t),Event(),0,0)
def fixture(page,en):
    v=View();v.page=page;v.en=en
    titles=['Overview','Script mods','DLC library','Graphics','Saves & backups','Radio','Advanced tools'] if en else ['总览','脚本模组','DLC 管理','画质设置','存档与备份','电台','高级工具']
    v.title=u(titles[page]);v.subtitle=u('Preview with sample data / Not connected to a Switch' if en else '界面预览 · 示例数据，未连接 Switch 实机')
    v.status=u('Preview fixture / Native C renderer' if en else '示例数据 · 使用实际 C 界面代码渲染');v.primary=u('A  Review selection' if en else 'A  查看确认内容')
    v.subtitle=u((['','Review details before installing.','Install, register and inspect add-ons.','Choose a preset or adjust details.','Select a save, backup or target slot.','Install or replace a radio station.','Gameconfig parameters, diagnostics and 4-core patches.'] if en else ['','选择模组，查看说明，确认后安装。','导入扩展内容，检查资源和注册状态。','选择画质预设，或逐项调整。','选择故事进度，恢复备份，或切换目标槽位。','安装自定义电台运行包，或导入电脑生成的成对电台文件。','调整 gameconfig 参数、维护诊断与管理四核补丁。'])[page])
    v.status=u('Preview with sample data' if en else '界面预览 · 示例数据')
    v.empty_title=u('No external scripts yet' if en else '还没有外部脚本');v.empty_body=u('Place .nsc files below, then choose Rescan. Built-in mods need no file copying.' if en else '把 .nsc 文件放入下方目录，再选择「重新扫描」。也可以切到「内置模组」直接安装。');v.empty_path=b'sdmc:/switch/gta5save/script/'
    if page==0:
        v.subtitle=u('Player  Alex    /    Save slots  3' if en else '玩家  Alex    /    存档槽位  3')
        desc=['Install scripts or restore originals','Import and manage add-ons','Choose a preset or adjust details','Back up, restore or convert saves','Manage stations and Self Radio','Diagnostics, settings and 4-core patches'] if en else ['内置模组、外部脚本与还原','导入扩展内容，管理注册状态','切换预设，微调画面细节','进度存档、历史备份与转换','自定义电台与原电台替换','性能参数、维护诊断与 4 核补丁']
        for i in range(6):row(v,titles[i+1],desc[i],'')
    elif page==1:
        v.status=u('Restart GTA after installation.' if en else '内置模组无需拷文件，写入完成后重启游戏。')
        v.primary=u('A  Review installation' if en else 'A  查看安装确认')
        v.section_count=3
        for i,t in enumerate(['Built-in mods','External scripts','Restore stock'] if en else ['内置模组','外部脚本','恢复官方']):v.sections[i]=u(t)
        row(v,'MEGATARD v1.1' if en else 'MEGATARD v1.1','By Geekmaxxer / 3 scripts' if en else '作者 Geekmaxxer / 3 个脚本文件','Bundled' if en else '已内置','Conflicts with classic ragemenu.\nConflict checks run automatically. Restart the game after installation.' if en else '旧版 Switch 专用 · 含 ScriptHookV-NX 1.4.1 Preview。\n安装会覆盖同名脚本。互斥检测与回读校验自动执行，完成后重启游戏。')
        row(v,'Classic ragemenu' if en else '经典 ragemenu 简体','By maritoguionyo / 3 scripts' if en else '作者 maritoguionyo / 3 个脚本文件','Bundled' if en else '已内置')
        row(v,'Classic ragemenu (original English)' if en else '经典 ragemenu 原版英文','By maritoguionyo / 3 scripts' if en else '作者 maritoguionyo / 3 个脚本文件','Bundled' if en else '已内置')
        row(v,'HotCoffee + Zombies' if en else '热咖啡 + 丧尸','By Je11yb0ne / CinnamonCoffee','Bundled' if en else '已内置')
        row(v,'HotCoffee' if en else '热咖啡（不含丧尸）','By Je11yb0ne / CinnamonCoffee','Bundled' if en else '已内置')
        buttons(v,['Install selected','Rescan','Folder & status'] if en else ['安装所选','重新扫描','目录与状态'])
    elif page==2:
        v.section_count=2;v.sections[0]=u('Installed' if en else '已安装');v.sections[1]=u('Ready to import' if en else '待导入')
        for name,badge in [('Los Santos Classics','Registered'),('Retro Garage','Registered'),('Coastal Road','Map issue')]:row(v,name,'48.2 MB / Models 6 Maps 0 Textures 8',badge,'Folder: classics\nSpawn: classic01\nRegistration updates both required configurations.' if en else '目录：classics\n刷车名：classic01\n注册会同时更新两处游戏配置。建议每次少量添加，再重启游戏验证。')
        buttons(v,['Register / off','Rescan','Inspect','Convert','Hide HD','Delete DLC'] if en else ['注册 / 注销','重新扫描','检查资源','转换格式','屏蔽高清贴图','删除 DLC'])
    elif page==3:
        v.section_count=3
        for i,t in enumerate(['Presets','Fine-tune','Import XML'] if en else ['画质预设','逐项调整','导入配置']):v.sections[i]=u(t)
        for title,sub,badge in ([('Low / stock clocks','Minimum effects, suitable for stock clocks','Stock clocks'),('Medium / balanced','Official defaults, balanced visuals','Preset'),('Low + shadows','Keep shadows with lower effects','Preset'),('High / overclock','High settings for overclocked systems','Overclock'),('VSync off','Disable vertical sync only','Preset'),('All minimum','VSync off, all effects minimum','Preset')] if en else [('低画质（默频）','最低特效，适合默认频率使用','默频适用'),('中画质（默认）','官方默认画质，均衡选择','预设'),('低画质 + 阴影','低特效保留阴影，画面更有层次','预设'),('高画质（极限超频）','全特效，仅限极限超频使用','需超频'),('关闭 VSync','只关闭垂直同步','预设'),('全项最低','关闭 VSync，所有特效最低','预设')]):row(v,title,sub,badge)
        buttons(v,['Apply selected','Check paths','Rescan'] if en else ['应用所选','路径检查','重新扫描'])
    elif page==4:
        v.section_count=4
        for i,t in enumerate(['Story saves','Backups','Target slot','Convert to NX'] if en else ['进度存档','历史备份','目标槽位','存档转换']):v.sections[i]=u(t)
        for n,t in [('4%','序章初入洛圣都'),('20%','崔佛登场'),('31.6%','佩立托银行前夕'),('61.1%','终局大干一票'),('100%','完美全通关')]:row(v,n+' Story progress' if en else n+' '+t,'Write to the selected target slot' if en else '确认后写入当前目标槽位','Bundled' if en else '内置')
        buttons(v,['Write selected','Refresh','Save pending'] if en else ['写入所选','刷新列表','保存待写入修改']);v.buttons[2].disabled=1
    elif page==5:
        v.section_count=3
        for i,t in enumerate(['Self Radio','Replace station','Setup guide'] if en else ['自定义电台','替换原电台','使用说明']):v.sections[i]=u(t)
        v.empty_title=u('No radio packages found' if en else '没有找到电台安装包')
        v.empty_body=u('Runtime not bundled. Read Setup guide, prepare a package folder containing package.txt, then rescan.' if en else '运行包未内置。先阅读「使用说明」，准备包含 package.txt 的安装包文件夹，再重新扫描。')
        v.empty_path=b'sdmc:/switch/gta5save/packages/'
        buttons(v,['Install selected','Restore backup','Check status','Rescan','Recover interrupted','Setup guide'] if en else ['安装所选','还原备份','检查状态','重新扫描','中断恢复','使用说明'])
        for i in range(3):v.buttons[i].disabled=1
    else:
        v.section_count=3;v.sections[0]=u('Parameters' if en else '参数调整');v.sections[1]=u('Diagnostics' if en else '维护诊断');v.sections[2]=u('4-core patches' if en else '4 核补丁')
        for name,value in [('Vehicle pool','256'),('Pedestrian pool','200'),('Streaming budget','512'),('Traffic density','100')]:row(v,name,'gameconfig.xml / 0 ~ 1024',value)
        buttons(v,['Write changes','Decrease','Increase','Restore stock','Diagnose paths'] if en else ['写入参数','减小数值','增大数值','恢复原版','路径自检']);v.buttons[0].disabled=1
    return v

def main():
    a=argparse.ArgumentParser();a.add_argument('--library',required=True);a.add_argument('--out',required=True);a.add_argument('--font');args=a.parse_args()
    out=Path(args.out);out.mkdir(parents=True,exist_ok=True)
    candidates=[args.font,r'C:\Windows\Fonts\msyh.ttc','/usr/share/fonts/opentype/noto/NotoSansCJK-Regular.ttc']
    font_path=next((x for x in candidates if x and Path(x).exists()),None)
    if not font_path:raise RuntimeError('Pass --font with a CJK-capable TrueType font')
    lib=c.CDLL(str(Path(args.library).resolve()));lib.ui_render.argtypes=[c.POINTER(Canvas),c.POINTER(State),c.POINTER(View)]
    lib.ui_report_max_scroll.argtypes=[c.POINTER(Canvas),c.c_char_p];lib.ui_report_max_scroll.restype=c.c_int
    fonts={};image=draw=None
    def font(n):
        if n not in fonts:fonts[n]=ImageFont.truetype(font_path,n)
        return fonts[n]
    @Rect
    def rect(ctx,x,y,w,h,col):draw.rectangle((x,y,x+w-1,y+h-1),fill=rgb(col))
    @Text
    def text(ctx,x,y,size,s,col):
        f=font(size);string=s.decode('utf-8')
        # Native draw_text uses y+size as the baseline. Works with Pillow 7+.
        ascent=f.getmetrics()[0]
        draw.text((x,y+size-ascent),string,font=f,fill=rgb(col))
    @Measure
    def measure(ctx,s,size):
        f=font(size);string=s.decode('utf-8');return int(f.getlength(string)) if hasattr(f,'getlength') else f.getsize(string)[0]
    @Hit
    def hit(*args):pass
    canvas=Canvas(None,rect,text,measure,hit)
    names=['overview','mods','dlc','graphics','saves','radio','advanced']
    for en in (0,1):
        for page in range(7):
            image=Image.new('RGB',(1280,720));draw=ImageDraw.Draw(image);v=fixture(page,en);s=State(page,0,0,0,0,0)
            lib.ui_render(c.byref(canvas),c.byref(s),c.byref(v));image.save(out/(names[page]+('-en' if en else '-zh')+'.png'))
        v=fixture(4,en);v.section=3;v.row_count=0;s=State(4,3,0,0,0,0)
        v.subtitle=u('PC / legacy Switch  >  gtav-nx · TU27' if en else 'PC / 旧版 Switch  →  gtav-nx · TU27')
        v.primary=u('A  Convert & install' if en else 'A  转换并安装')
        v.status=u('Target  SGTA50000     |     Profile  B13EBABEBABEBABE' if en else '目标槽位  SGTA50000     |     gtav-nx 用户  B13EBABEBABEBABE')
        sample_rows=(
            [('PC Legacy · Franklin','Story progress 20% · PC Legacy','SD'),
             ('PC Enhanced · Michael','Story progress 31.6% · PC Enhanced','SD'),
             ('4% Prologue','Story progress 4% · bundled save','Bundled'),
             ('100% Completion','Story progress 100% · bundled save','Bundled')] if en else
            [('Scouting the Port','SGTA50000 · 进度 20.6%','SD'),
             ('The Merryweather Heist','SGTA50001 · 进度 31.6%','SD'),
             ('序章存档','内置存档 · 进度 4%','内置'),
             ('全通关存档','内置存档 · 进度 100%','内置')])
        for name,sub,badge in sample_rows:
            row(v,name,sub,badge,'Target SGTA50000 · existing files are backed up before replacement.' if en else '目标槽位  SGTA50000\n\n写入前备份现有正文和 header。\n游戏运行时请先退出 gtav-nx。')
        buttons(v,['Convert & install','Export only','Previous slot','Next slot','Rescan','View gtav-nx saves'] if en else ['转换并安装','仅转换导出','上一槽位','下一槽位','重新扫描','查看 gtav-nx 存档'])
        image=Image.new('RGB',(1280,720));draw=ImageDraw.Draw(image)
        lib.ui_render(c.byref(canvas),c.byref(s),c.byref(v));image.save(out/('convert-en.png' if en else 'convert-zh.png'))
        if hasattr(lib,'core4_preview'):
            v=fixture(6,en);s=State(6,2,0,0,0,0)
            lib.core4_preview(c.byref(v),en)
            image=Image.new('RGB',(1280,720));draw=ImageDraw.Draw(image)
            lib.ui_render(c.byref(canvas),c.byref(s),c.byref(v));image.save(out/('core4-en.png' if en else 'core4-zh.png'))
        else:
            v=fixture(6,en);v.section=2;v.row_count=0;s=State(6,2,0,0,0,0)
            row(v,'Enable core 4 (required)' if en else '启用第 4 核（必需）','sdmc:/atmosphere/titles/0100b00b51230000/exefs/main.npdm','Missing' if en else '未安装')
            row(v,'Scheduler mask (optional)' if en else '调度器掩码（可选）','IPS32 / 29 B / atmosphere/exefs_patches/core4/','Missing' if en else '未安装')
            row(v,'Switch NPDM folder' if en else '切换 NPDM 目录','contents / titles','titles')
            row(v,'Check patch files' if en else '检查补丁文件','SHA-256','Read only' if en else '只读')
            buttons(v,['Run selected','Switch folder','Check files'] if en else ['执行所选','切换目录','检查补丁'])
            image=Image.new('RGB',(1280,720));draw=ImageDraw.Draw(image)
            lib.ui_render(c.byref(canvas),c.byref(s),c.byref(v));image.save(out/('core4-en.png' if en else 'core4-zh.png'))
        for kind in ('empty','confirm','report'):
            image=Image.new('RGB',(1280,720));draw=ImageDraw.Draw(image);v=fixture(1,en);s=State(1,0,0,0,0,0)
            if kind=='empty':v.row_count=0;v.section=1;s.section=1;v.buttons[0].disabled=1
            else:
                v.dialog=1 if kind=='confirm' else 2;v.dialog_title=u('Confirm installation?' if en else '确认安装此模组？')
                v.dialog_confirm=u('A  Install' if en else 'A  确认安装')
                v.dialog_body=u('MEGATARD v1.1\nTarget: update2.rpf / script_rel.rpf\n\nConflict checks and archive backup run before installation.\n\nFiles are verified after writing. Restart GTA after installation.\n\nBackup: update2.rpf.bak\n\nScroll up and down to review the full change.' if en else 'MEGATARD v1.1\n目标：update2.rpf / script_rel.rpf\n\n安装前执行冲突检测和资源包备份。\n\n写入后回读校验。完成后重启游戏。\n\n备份：update2.rpf.bak\n\n按上和下可查看完整确认内容。')
                v.dialog_max_scroll=lib.ui_report_max_scroll(canvas,v.dialog_body)
            lib.ui_render(c.byref(canvas),c.byref(s),c.byref(v));image.save(out/(kind+('-en' if en else '-zh')+'.png'))
    print('Rendered',24,'previews using source/ui.c with sample data.')

if __name__=='__main__':main()
