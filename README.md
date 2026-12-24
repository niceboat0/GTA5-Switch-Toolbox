# GTA5-Switch-Toolbox

[![Release](https://img.shields.io/github/v/release/niceboat0/GTA5-Switch-Toolbox)](https://github.com/niceboat0/GTA5-Switch-Toolbox/releases)
[![Build and UI checks](https://github.com/niceboat0/GTA5-Switch-Toolbox/actions/workflows/build.yml/badge.svg)](https://github.com/niceboat0/GTA5-Switch-Toolbox/actions/workflows/build.yml)

中文 | [English](README.en.md)

GTA V Switch 移植版的多功能工具箱，用于脚本模组、DLC、画质配置、故事模式存档、电台和高级补丁管理。

当前版本是 **v7.3.0**，采用雾白、钴蓝和墨蓝配色的全新界面。一级菜单固定在顶部，首页以六张卡片直达脚本模组、DLC 管理、画质设置、存档与备份、电台和高级工具。内置存档转换器、gtav-nx 存档管理与可撤销的 4 核补丁。

> 原版脚本、DLC、画质和电台功能面向旧版 Switch 移植 `0100b00b51230000`。gtav-nx 的存档转换和管理独立于这些模组功能。部分功能尚未完成真实 Switch 验证，详见下方“已知限制”。

## 下载与安装

从 [Releases](https://github.com/niceboat0/GTA5-Switch-Toolbox/releases/latest) 下载最新版本。

- **`GTA5-Switch-Toolbox-7.3.0-SD.zip`** 已按 SD 卡目录整理，解压到 SD 卡根目录即可。
- **`gta5save.nro`** 也可以单独复制到 SD 卡 `/switch/gta5save.nro`，再从 hbmenu 启动。建议使用完整内存模式。
- **`GTA5-Switch-Toolbox-7.3.0.zip`** 包含完整源码、RomFS、测试和构建文件。
- **`SHA256SUMS.txt`** 可用于核对发布文件。

## 使用前必读

写入 RPF、运行文件或 gtav-nx 存档前，请完全退出游戏并准备可独立恢复的备份。

```text
SD:/atmosphere/contents/0100b00b51230000/romfs/update/update.rpf
SD:/atmosphere/contents/0100b00b51230000/romfs/update/update2.rpf
SD:/switch/gtav-nx/data/user/B13EBABEBABEBABE/545408A7/
```

- `update2.rpf` 包含脚本模组和相关运行资源。
- `update.rpf` 包含 gameconfig 和 `dlclist.xml`。
- 4 核补丁还会改动 `exefs/main.npdm` 或 `exefs_patches`。
- 转换与安装存档前，请另存整个 `545408A7` 文件夹。
- 工具箱内置两段存档转换密钥，它们已经随公开源码和 NRO 发布，可被任何持有者读取。请妥善处理包含个人存档信息的转换结果和日志。

工具箱会为部分写入保留 `.gta5save.bak`、`.core4.bak`、`.mg11.*.bak` 等回退文件，并在失败时尝试回滚。删除 DLC 时会移动到 `/switch/gta5save/trash/`。自动回滚不能代替独立备份，断电、存储故障或空间不足仍可能造成损坏。

## 界面与操作

原生 1280×720 界面支持手柄和触屏，中英文跟随系统语言。顶部一级菜单可切换工作区，列表与操作栏分开，长确认框和报告可以滚动。

| 操作 | 手柄 | 触屏 |
|---|---|---|
| 切换工作区 | 顶部栏左右选择，按 A 打开，按十字键下进入内容。L / R 也可快速切页 | 点击顶部标签 |
| 返回顶部 | B | 点击顶部标签 |
| 选择条目 | 十字键或任一摇杆上下 | 点击列表项，上下滑动列表 |
| 切换列表分区 | 在首行按上进入分区，左右选择，按十字键下返回列表 | 点击分类标题 |
| 使用操作栏 | X 在列表和操作栏间切换，左右选择，A 执行 | 点击按钮 |
| 应用内容 | 按 A 查看确认内容，再按 A 执行 | 点击主按钮后确认 |
| 调整数值 | 画质或高级参数中使用 ZL / ZR，可长按 | 点击减小或增大 |
| 取消或返回 | B | 点击取消或返回 |
| 退出 | +，存在未保存修改时会先确认 | 屏幕退出入口 |

## 主要功能

### 存档转换与 gtav-nx

- 支持 PC Legacy、PC Enhanced 和旧版 Switch 故事模式存档的正向转换。
- 将待转换文件放在 `/switch/gta5save/convert/`，也可以直接选择已检测到的游戏进度或历史备份。单个输入文件上限为 16 MiB。
- 转换页面读取并显示旧存档 header 中的名称和进度百分比。
- 支持 `SGTA50000` 至 `SGTA50014`。首次进入时默认选择第一个空槽，也可以手动切换槽位。
- 优先使用 `/switch/gtav-nx/data/user/B13EBABEBABEBABE/545408A7/`。该目录不存在时，只采用唯一的其他非零用户目录。
- “转换并安装”会备份目标正文和 header，再把结果写入选定槽位。备份位于 `/switch/gta5save/nx-backups/`。
- “仅转换导出”写入 `/switch/gta5save/converted/<槽位>/`，不会改动 gtav-nx 数据。
- “查看 gtav-nx 存档”会列出已发现的槽位、名称、进度和文件大小。
- 转换或安装时会检查其他槽位的 header。若旧 header 指向了别的槽位，可通过“修复错位档名”备份并修正，避免游戏显示“两个相同档名”的存档提示。
- 安装替换存档前请先退出 gtav-nx，避免游戏和工具箱同时写入。

转换器不包含网页版本的修复模式、缩略图生成和 ZIP 打包，只实现正向转换、存档浏览、槽位安装及错位档名修复。

### 脚本模组

- “内置模组”“外部脚本”“恢复官方”分区独立显示，安装和恢复操作均需确认。
- 外部 `.nsc` 文件放在 `/switch/gta5save/script/`，返回页面后重新扫描。
- 工具保留互斥检测、同名覆盖、写入前备份和回读校验。
- MEGATARD 与经典 ragemenu 默认按 **L + 十字键下** 呼出，热咖啡按 **B + 十字键右** 呼出。
- “恢复官方”只恢复对应脚本条目，不会自动清理第三方运行文件。

### DLC 管理

- “已安装”支持注册、PC 格式转换、隐藏高清贴图和删除。“待导入”用于扫描、转换、校验和导入。
- 将包含 `dlc.rpf` 的文件夹放入 `/switch/gta5save/dlc/` 后重新扫描。
- 游戏读取目录为 `/atmosphere/contents/0100b00b51230000/romfs/update/switch/dlcpacks/`。
- PC 格式的 DLC 会在导入时自动转换为 Switch 格式，原始包保持不变。
- “检查资源”会列出车辆模型、刷车名和 `_hi` 配对结果。复杂或受限归档会明确标记为检查不完整，资源检查也不能证明具体 DLC 可在游戏中稳定运行。
- 删除 DLC 时文件会移到 `/switch/gta5save/trash/`，可手动恢复后重新注册。

### 画质设置

- 默认显示预设，默频适用的选项排在前面。
- 逐项调整先保存在内存中，确认保存后才写入检测到的游戏存档目录。
- XML 导入来源位于 `/switch/gta5save/`。
- 高画质预设需要较高的 CPU/GPU 频率，实际帧率和稳定性取决于设备、超频配置和游戏场景。

### 电台

- 支持安装经过校验的 Self Radio 包或成对的 Radio Editor 输出。
- 提供来源哈希检查、目标内容检查、备份、还原和中断恢复。
- 仓库不包含 Self Radio 运行包。请按 [电台说明](docs/RADIO.zh.md) 准备匹配版本的运行文件和验证清单。

### 高级工具与 4 核补丁

- 保留手动 gameconfig 参数、恢复原版、路径自检和回读校验。
- 参数写入和恢复都需要确认，报告可上下滚动，按 `+` 退出不会自动保存尚未提交的修改。
- 4 核补丁位于“高级工具 → 4 核补丁”，安装与撤销相互独立于其他高级参数。

## MEGATARD v1.1 Hard

MEGATARD v1.1 Hard 已内置在“脚本模组 → 内置模组”。安装操作只会在确认后写入游戏目录，单独更新 NRO 不会修改游戏。

- 适用于旧版 Switch 移植 `0100b00b51230000`，上游标注构建为 `6e3e9b3af5746e74b615bd981080c9271bc226620`。
- 工具写入 Hard 包的三个脚本及 ScriptHookV-NX v1.4.1 Preview 配套文件，同时保留现有 `subsdk4`、`runtime.ini`、插件和设置。
- 检测到不同的自定义 `main.npdm` 时会阻止安装，避免覆盖未知权限配置。
- 被替换的运行文件会在原位置保存为 `.mg11.序号.bak`。
- 安装前请完全退出游戏，并备份 `update2.rpf`、exefs、按键绑定和菜单设置。
- 菜单默认按 **L + 十字键下** 呼出。进入 **Menu Settings → Language → Chinese** 可切换中文。自定义组合键优先。

详细步骤见 [Hard 安装说明](docs/MG11/how%20to%20install.txt)。上游尚未完成真实 Switch 字形与运行验证。

## 4 核补丁

两个文件来自 `core4_only.zip`，已经内置到 NRO。进入“高级工具”后切换到“4 核补丁”。没有 `update.rpf` 也可以进入此页面。

1. **启用第 4 核（必需）** 会把 `main.npdm.4core.bin`（1,604 B）写为 `main.npdm`。补丁修改 ACID 与 ACI0 中的 KernelFlags，把最大核心编号从 2 提升到 3。
2. **调度器掩码（可选）** 对应 29 B 的 IPS32 文件 `680ae3362fdd13a93848465cf1865e108c89ce09.ips`，仅适用于 Build ID 为 `680ae3362fdd13a93848465cf1865e108c89ce09` 的游戏。它调整 `gtaSched` 和 `ShapeTestAsyncSched` 的线程掩码。
3. 工具按已有文件和环境选择 `contents` 或 `titles` 目录，也可手动切换。写入前会确认，并拒绝覆盖来历不明的不同配置。
4. MEGATARD v1.1 Hard 已允许第 4 核。若同时需要菜单与独立补丁，先安装菜单。若之前安装过独立 4 核配置，请先按撤销顺序恢复。
5. 其他补丁目录存在同名 IPS 时会停止安装。不同名称的 IPS 仍可能修改相同位置，需要手动核对。

```text
/atmosphere/titles/0100b00b51230000/exefs/main.npdm
/atmosphere/contents/0100b00b51230000/exefs/main.npdm
/atmosphere/exefs_patches/core4/680ae3362fdd13a93848465cf1865e108c89ce09.ips
```

撤销时先撤销调度器，再撤销四核配置。原有文件保存在目标旁的 `.core4.bak`，校验记录为 `.core4.sha256`，临时文件为 `.core4.part`。中断或校验异常时请保留这些文件，确认原件后再手动恢复。工具无法自动读取运行中的核心使用情况，也无法对所有游戏版本验证 Build ID。

## 内置模组

| 模组 | 作者 | 槽位 |
|---|---|---|
| MEGATARD v1.1 Hard | Geekmaxxer / MEGATARD | `ragemenu` |
| 经典 ragemenu 原版英文 | maritoguionyo | `ragemenu` |
| 经典 ragemenu 简体 10 月 7 日版 | maritoguionyo | `ragemenu` |
| 热咖啡与丧尸 | Je11yb0ne / CinnamonCoffee | `simple_zombies` |
| 热咖啡（不含丧尸） | Je11yb0ne / CinnamonCoffee | `simple_zombies` |

MEGATARD 与经典 ragemenu 共用 `ragemenu` 槽位，热咖啡两个版本共用 `simple_zombies` 槽位。安装新的版本会替换当前槽位内容并先创建备份。

官方原版脚本位于 `romfs/stock_scripts/`，提取自 build 2699 的原版 `update2.rpf`，使用 RSC7 资源格式。

## 常用目录

| 路径 | 用途 |
|---|---|
| `/switch/gta5save/script/` | 外部 `.nsc` 脚本 |
| `/switch/gta5save/dlc/` | 待导入的 DLC 文件夹 |
| `/switch/gta5save/convert/` | 待转换的故事模式存档 |
| `/switch/gta5save/converted/` | 仅转换导出的结果 |
| `/switch/gta5save/nx-backups/` | gtav-nx 存档写入前备份 |
| `/switch/gta5save/trash/` | 移出的 DLC 回收目录 |
| `/switch/gta5save/write_fail.log` | 写入失败诊断日志 |

## 构建与测试

构建需要 devkitPro A64 工具链，入口为仓库中的 `Makefile`。

```bash
make
```

构建产物为 `gta5save.nro`。GitHub Actions 会执行 UI、导航、存档保护、转换器、脚本与包后端测试，并使用 `devkitpro/devkita64` 构建 NRO。当前 `v7.3.0` 的 Switch 构建与 `ui-checks` 均已通过。

主机的无界面测试使用临时 RPF、模拟存档和夹具，不能替代真实 Switch 上的字形、性能、超频和游戏兼容性验证。

## 已知限制

- 尚未在真实 Switch 上完整验证转换后的存档、MEGATARD v1.1 中文字形、4 核调度和部分写入流程。
- 存档转换器只支持正向转换和本工具箱提供的 gtav-nx 管理功能，不包含网页版修复模式、缩略图和 ZIP 导出。
- 4 核补丁不会自动判断所有游戏的 Build ID，也不能确认游戏启动后核心是否按预期调度。
- Self Radio 只提供安装与管理流程，运行包需另行取得。
- 旧版脚本、DLC 和画质功能面向 `0100b00b51230000`，不会把旧版模组转换为 gtav-nx 模组。

## 致谢

- **[quatr3ll / quat](https://github.com/quatr3ll/gtav-recomp-save-converter)** 提供了 [gtav-recomp-save-converter](https://quatr3ll.github.io/gtav-recomp-save-converter/?target=switch) 的转换流程、兼容处理和 TU27 模板基础，使内置 PC 与 Switch 存档转换成为可能。转换器代码采用 MIT License，许可全文保存在 [`romfs/converter/LICENSE`](romfs/converter/LICENSE)。
- **[LoLrD](https://github.com/LoLrD/gtav-nx/)** 的 [gtav-nx](https://github.com/LoLrD/gtav-nx/) 项目提供了用户目录、`545408A7` 存档布局、槽位目录、header 结构和实际游戏内存档行为的参考。
- **[Geekmaxxer](https://github.com/Geekmaxxer)** 制作了 [MEGATARD GTA5-NX Menu](https://github.com/Geekmaxxer/GTA5NX-MG-Menu)、[GTA5-NX-Tutorial](https://geekmaxxer.github.io/GTA5-NX-Tutorial/) 和 [RPF Radio Editor](https://github.com/Geekmaxxer/gta-radio-editor)，并维护相关工具链分支与脚本写入实现。
- **MEGATARD (@Geekmaxver)** 创作了 [ScriptHookV-NX](https://github.com/Geekmaxxer/ScriptHookV-NX)，为 MEGATARD 菜单及相关运行组件提供基础。
- **[QuickJS-NG](https://github.com/quickjs-ng/quickjs)** 为内置 JavaScript 转换核心提供可嵌入运行时，许可全文保存在 [`vendor/quickjs/LICENSE`](vendor/quickjs/LICENSE)。
- **[Je11yb0ne](https://github.com/Je11yb0ne)** 与 **CinnamonCoffee** 提供了 [HotCoffee-NX](https://github.com/Je11yb0ne/HotCoffee-NX) 的热咖啡与丧尸脚本。
- **maritoguionyo** 制作并分发了经典 ragemenu v13 的 Switch 版本，包括原版英文与简体中文版本。
- **[ShinyWasabi](https://github.com/ShinyWasabi)** 制作了经典 ragemenu 所使用的 [RageMenu](https://github.com/ShinyWasabi/RageMenu) 菜单基础。
- **[devkitPro](https://devkitpro.org/)** 与 **[switchbrew/switch-tools](https://github.com/switchbrew/switch-tools)** 提供了交叉编译工具链和 NRO 打包工具。
- 感谢 GTA V Switch 移植社区、Geekmaxxer 教程站、GBAtemp 社区以及所有提交测试样本、问题报告和兼容性反馈的用户。

第三方组件和资源的版权归各自作者所有。相关许可、通知和来源记录随仓库保存在 `romfs/converter/LICENSE`、`vendor/quickjs/LICENSE`、`docs/MG11/` 和 `romfs/builtin_mods/megatard/`。
