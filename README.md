# GTA5-Switch-Toolbox

## 界面与操作

总览提供六个入口。用方向键移动，按 A 打开，或直接触摸卡片。L / R 切页，B 返回顶部导航。在顶部按左右选页，按下进入内容。
在列表首行按上可切换分栏。按 X 在列表和操作栏之间切换。确认窗口内可上下滚动查看长内容，按 A 执行，按 B 取消。存档转换位于「存档与备份」，4 核补丁位于「高级工具」。

## 高级工具 → 4 核补丁

两个补丁均已从 core4_only.zip 内置到 NRO。请完全退出游戏，进入「高级工具」，将焦点移到分栏后按左右切到「4 核补丁」。没有 update.rpf 也可以进入。按 A 查看确认内容，按 B 取消。触屏可点选条目后点「执行所选」。

1. 核对第一行的写入路径。已有 main.npdm 时优先选择它所在的目录，两边都有时优先 contents。如果没有文件，已存在本游戏的 contents 目录时选 contents，否则选 titles。可手动「切换目录」，这不会移动文件。新版 Atmosphère 使用 contents，旧版使用 titles。请勿重复安装。
2. 选择「启用第 4 核（必需）」。工具将 main.npdm.4core.bin（1,604 B）写为 main.npdm。它只替换与补丁仅有两处核心上限差异的原版文件。陌生配置会保留。
3. MEGATARD v1.1 Hard 已允许第 4 核，检测到该文件时保留菜单的 SD 权限。如果两者都需要，请先装菜单。如果先前装了独立四核配置，请先按下方顺序撤销，再装菜单。
4. 按需选择「调度器掩码（可选）」。仅在游戏 Build ID 为 680ae3362fdd13a93848465cf1865e108c89ce09 时使用。IPS32 文件为 29 B。目标位置的同名旧文件会备份。其他子目录有同名 IPS 时停止，请先核实并移走重复补丁。不同名称的 IPS 也可能修改相同位置，请另外核对。
5. 用「检查补丁」查看文件状态，再重新启动游戏。工具无法自动核对游戏 Build ID 或运行时的核心使用情况。尚未实机验证。

**目标路径**（NPDM 二选一）

    /atmosphere/titles/0100b00b51230000/exefs/main.npdm
    /atmosphere/contents/0100b00b51230000/exefs/main.npdm
    /atmosphere/exefs_patches/core4/680ae3362fdd13a93848465cf1865e108c89ce09.ips

**撤销**  先撤销调度器，再撤销四核配置。选中已安装项并按 A 确认。原有文件保存在目标旁的 .core4.bak，校验记录为 .core4.sha256。没有原件时仅移除本工具安装的副本。手动放入的同版文件和菜单自带配置保持不变。
发生中断或校验异常时请保留所有相关文件，检查 .core4.part、.core4.bak 和校验记录，确认原件后再手动恢复。撤销后若恢复旧调度补丁，请核对兼容性。

## 7.3.0 本地测试版

## MEGATARD v1.1 · Hard 包

在「脚本模组 → 内置模组 → MEGATARD v1.1」确认安装。仅更新工具箱不会改动游戏。先完全退出游戏，备份 update2.rpf、exefs、绑定和设置。适用于旧版 Switch 0100b00b51230000，作者标注构建 6e3e9b3af5746e74b615bd981080c9271bc226620。gtav-nx 的存档功能独立于此菜单。

工具写入 Hard 包的三个原始脚本和 ScriptHookV-NX v1.4.1 Preview 配套文件，保留 subsdk4、runtime.ini、插件及设置。已有不同的 main.npdm 会阻止安装，请保留自定义权限，勿直接覆盖。运行文件被替换前在原位置加 .mg11.序号.bak 后缀备份。手动回退需一并恢复 update2.rpf 与原有运行文件，原来没有的配套文件需移出。恢复官方脚本不会自动移除运行文件。

重启后进入故事模式，默认按 L + 十字键下，选择 Menu Settings → Language → Chinese。自定义组合键优先。上游未完成实机字形验证。详见 [Hard 安装说明](docs/MG11/how%20to%20install.txt) 和 [菜单源码](https://github.com/Geekmaxxer/GTA5NX-MG-Menu)。

Based on ScriptHookV-NX by MEGATARD (@Geekmaxver). Original source: https://github.com/Geekmaxxer/ScriptHookV-NX

新版以[使用说明](使用说明.md)为准。一级菜单移至顶部，按 B 返回顶部，左右选页，A 打开，下进入内容。存档 → 存档转换可读取名称和进度，优先使用 `/switch/gtav-nx/data/user/B13EBABEBABEBABE/545408A7/`，该目录不存在时再扫描其他 profile。首次进入时默认选第一个空槽，转换前备份原文件，并检查其他槽位 header 是否错误指向同一存档。页面提供 gtav-nx 存档查看，也可以只导出。转换器内含密钥。脚本和 DLC 写入增加整包备份和错误回滚，删除 DLC 改为移至回收目录。以下为原版历史说明。

GTA V Switch 移植版（Title ID `0100b00b51230000`）的多功能工具箱 NRO ——
DLC 管理、脚本 MOD 安装/还原、画质预设、内置模组，一个 .nro 全搞定。


中文 | [English](README.en.md)

## ⚠️ 使用前必读：备份 update.rpf 和 update2.rpf

**强烈建议先备份**，任何 RPF 写入操作（装 mod / 卸载 mod / 还原官方 / 性能调参写入）都有小概率翻车：

```
SD卡:/atmosphere/contents/0100b00b51230000/romfs/update/update.rpf     （约 900MB）
SD卡:/atmosphere/contents/0100b00b51230000/romfs/update/update2.rpf    （约 700MB）
```

把这两个文件都复制一份到电脑或 SD 卡其他位置。出问题时拷回去即可完全恢复：
- **update2.rpf**：脚本 mod 装在里面（script_rel.rpf）
- **update.rpf**：gameconfig（性能调参）和 dlclist.xml（DLC 注册）在里面

工具内的「还原官方脚本」只还原 3 个脚本条目，**不能替代完整备份**。

## v7.2.4 DLC 自动转换导入

- 修复现代界面禁用 PC 格式待导入条目的问题。在「待导入」选择 DLC，按 A 并确认，自动复制、转换为 Switch 格式、校验并注册，原始包保持不变。
- 使用扫描时记录的源目录；无效 RPF、转换失败或未完成的压缩内嵌 RPF 转换会停止注册。失败提示保留，不再立刻被重新扫描状态覆盖。
- 本版包含 v7.2.3 的写入错误诊断。主机测试不能代替具体车辆/地图包的实机兼容性验证。

## v7.2.3 写入错误诊断（待实机验证）

- 修复未找到游戏存档目录时误报 `/switch/gta5save/` 写权限；提示先在游戏内保存并退出，再重新扫描。
- 画质仅写入检测到的游戏存档目录。SD 卡 XML 作为导入来源，不能因只写到了来源文件而显示应用成功。
- 检查备份目录创建、完整写入、刷新、关闭及原生存档提交结果；失败保留待写入状态和原档备份。日志记录操作、阶段、路径、errno 与提交结果。
- 日志优先写入 `/switch/gta5save/write_fail.log`；该目录不可用时尝试 SD 卡根目录 `gta5save-write-fail.log`。原用户反馈的版本和具体触发步骤尚未确认。

## v7.2.2 MEGATARD 中文恢复

- v1.0.5 内保留中文译文，但原来的语言入口和翻译分发不再启用中文。本版补回 **Chinese / 简体中文**，复用原有中文译文，保留原有六种语言及其编号。
- 在工具箱「脚本模组 → 内置模组」重新安装 **MEGATARD v1.0.5 中文恢复版**，重启游戏，按 **L + 十字键下** 呼出菜单；进入 **Settings → Language**，选 **Chinese / 简体中文** 后按 **A**。选择沿用原有存储方式保存。
- 中文恢复使用可复现的脚本补丁，范围和原始文件哈希见 [中文恢复说明](docs/MEGATARD.zh.md)。39 项字节码检查覆盖翻译、七个语言选项、保存和重新读取；游戏内显示与真实存档仍待实机验证。

## v7.2.1 摇杆与侧栏焦点

- 摇杆触发死区从 4000 提高至 12000，回中释放阈值为 8000，长按首次连移等待 450 ms，之后每 180 ms 移动一次。斜向输入选择主方向，减少焦点抖动；两个摇杆使用相同规则。
- 保留 **B 进入侧栏、A 打开页面**。A 打开后焦点继续留在侧栏，只有按右方向才进入内容区；在当前页重复按 A 不会重新加载页面。

## v7.2 操作与 DLC 优化

- 触屏支持列表和报告上下滑动；松手后才识别点击，拖动、多指及切页过程不会误触安装按钮。
- 方向键和左右摇杆：在列表按左或 B 进入侧栏，上下选择页面，A 打开并保持侧栏焦点，右方向进入内容区。侧栏再次按 B 返回总览；L/R 快捷切页保留。
- 切页采用约 160 ms 的淡入和轻微位移，不阻止操作。
- DLC 目录分帧读取，首次只加载当前分区，资源探测按可见条目进行；再次进入复用缓存。添加或替换文件后点「重新扫描」。
- 「检查资源」列出车辆模型/刷车名，合并大小写和 `_hi` 重复项，逐个检查模型配对；已安装及待导入包均可检查。读取归档目录和必要的内嵌数据，不再把完整 DLC 读进内存。复杂或受限归档会明确标为检查不完整。

## v7.1 电台与内置模组

- MEGATARD 更新至 v1.0.5，采用上游的三个脚本文件；v7.2.2 补回中文入口与翻译分发。
- 新增 **经典 ragemenu 原版英文**，作者 **maritoguionyo**，由用户提供原始 `ragemenu.nsc`。与经典汉化版、MEGATARD 共用槽位；选择安装会替换当前版本。经典版安装同时恢复官方 `shop_controller.nsc`，清理 MEGATARD 的对应脚本。
- 侧栏新增「电台」：自定义电台、替换原电台、使用说明。提供来源哈希检查、目标内容检查、备份、还原和中断恢复。
- **未内置 Self Radio 运行包**，NRO 单独安装不会启用电台。作者 v1.1 下载目录检查时为空；取得匹配运行包后，按 [电台说明](docs/RADIO.zh.md) 准备安装包。
- 模组和电台仍需实机验证。主机测试使用临时 RPF，不能证明游戏内运行正常。

## 功能与操作（v7.2）

原生 1280×720 界面：固定侧栏、总览入口、分区列表、所选内容说明、统一操作栏。
中英文自动跟随系统语言，兼容手柄与触屏，无需额外界面库。

1. 下载构建产物 `gta5save.nro`，放到 SD 卡 `/switch/`，从 hbmenu 启动。
2. 在「总览」直接打开脚本模组、DLC、画质、存档、电台或高级工具。
3. 选择列表项，查看右侧说明；按 A 或点操作栏按钮打开确认，确认后才写入。

| 操作 | 手柄 | 触屏 |
|---|---|---|
| 切换工作空间 | 左 / B 进入侧栏，上下选，A 打开并保持侧栏焦点，右方向进入内容；L / R 快捷切页 | 点击侧栏 |
| 选择条目 | 十字键或任一摇杆上下 | 点击列表项（只选中），上下滑动列表 |
| 切换分区 | 在列表第一项按上，再按左右，按下进入列表 | 点击顶部分类 |
| 使用操作栏 | X 聚焦操作栏，左右选择，A 执行；X 或上返回列表 | 点击按钮 |
| 应用所选内容 | A，查看确认后再按 A | 点击主按钮，再点确认 |
| 调整数值 | 在逐项画质或高级参数列表中用 ZL / ZR，可长按 | 操作栏的减小 / 增大（画质） |
| 返回总览 / 取消弹窗 | B | 点击总览 / 取消按钮 |
| 退出 | +；有未保存修改时先确认 | — |

**脚本模组**：内置模组 / 外部脚本 / 恢复官方分开展示。内置模组直接选中安装；
外部 `.nsc` 放入 `/switch/gta5save/script/` 后重新扫描。同名覆盖、互斥检测与回读校验
沿用原有逻辑。游戏内呼出：MEGATARD/ragemenu 用 **L + 十字键下**，热咖啡用
**B + 十字键右**。脚本移除不会自动恢复官方，请按需要使用恢复官方分区。

**DLC 管理**：「已安装」处理注册、转换格式、屏蔽高清贴图和删除；「待导入」处理导入。
将含 `dlc.rpf` 的文件夹放到 `/switch/gta5save/dlc/` 后重新扫描。游戏读取目录为
`/atmosphere/contents/0100b00b51230000/romfs/update/switch/dlcpacks/`。
PC 格式会明确标记；选择后按 A 并确认，自动转换为 Switch 格式再注册导入。检查资源可查看详细报告。

**画质设置**：默认打开预设，默频适用选项排在前面。逐项调整留在内存，点击保存调整写入。
导入配置扫描 `/switch/gta5save/` 下的 XML。高画质仅适用于极限超频环境，实际帧数取决于设备。

**存档与备份**：进度存档、历史备份、目标槽位都有可见入口。转换页面显示来源名称和进度，能查看已发现的 gtav-nx 槽位。选择「转换并安装」会在 `/switch/gtav-nx/data/user/<profile>/545408A7/` 中备份后替换同名槽位。选择「仅转换导出」只生成 `/switch/gta5save/converted/` 文件。
选择进度存档或备份后，确认框显示目标路径；确认会载入并写入目标槽位。
写入前备份磁盘上的原存档；同秒备份使用独立目录，备份失败则取消写入。
切换槽位不会立即覆盖存档。未找到可用目标时禁止写入，先在游戏内创建存档。

**高级工具**：手动 gameconfig 参数、恢复原版、路径自检与回读校验。
参数写入与原版恢复均须确认；报告支持上下滚动。+ 退出不自动写入尚未保存的修改。

## 内置模组（romfs/builtin_mods/）

| 模组 | 作者 | 槽位 |
|---|---|---|
| MEGATARD v1.1 | Geekmaxxer | ragemenu |
| 经典 ragemenu 原版英文 | maritoguionyo | ragemenu |
| 经典 ragemenu 简体 10月7日版 | maritoguionyo | ragemenu（与上互斥） |
| 热咖啡+丧尸 | Je11yb0ne/CinnamonCoffee | simple_zombies |
| 热咖啡（不含丧尸） | Je11yb0ne/CinnamonCoffee | simple_zombies（与上互斥） |

官方原版脚本（romfs/stock_scripts/）从 build 2699 原版 update2.rpf 提取，RSC7 格式。

## 构建

需要 devkitPro A64 工具链（Windows 本机无 gcc，可用 Docker 交叉编译）：

```bash
make
```

产出 `gta5save.nro`，复制到 SD 卡 `/switch/gta5save.nro`，通过 hbmenu 启动。

## 致谢

- **[Geekmaxxer](https://github.com/Geekmaxxer)** —— [MEGATARD GTA5-NX Menu SDK](https://github.com/Geekmaxxer/GTA5NX-MG-Menu)
  （MEGATARD v1.0.5 原作者）、[GTA5-NX-Tutorial](https://geekmaxxer.github.io/GTA5-NX-Tutorial/) 教程站、
  [RPF Radio Editor](https://github.com/Geekmaxxer/gta-radio-editor)
- **[Je11yb0ne](https://github.com/Je11yb0ne)** —— [HotCoffee-NX](https://github.com/Je11yb0ne/HotCoffee-NX)
  （CinnamonCoffee 的 Switch 移植，含热咖啡+丧尸两个版本）
- **maritoguionyo** —— 经典 ragemenu v13 的 Switch 移植（无公开仓库，Discord 分发）
- **[ShinyWasabi](https://github.com/ShinyWasabi)** —— [RageMenu](https://github.com/ShinyWasabi/RageMenu)
  （经典 ragemenu 的菜单底座来源）
- GTA V Switch 移植社区（Geekmaxxer 教程站、GBAtemp）
