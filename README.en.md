# GTA5-Switch-Toolbox

[![Release](https://img.shields.io/github/v/release/niceboat0/GTA5-Switch-Toolbox)](https://github.com/niceboat0/GTA5-Switch-Toolbox/releases)
[![Build and UI checks](https://github.com/niceboat0/GTA5-Switch-Toolbox/actions/workflows/build.yml/badge.svg)](https://github.com/niceboat0/GTA5-Switch-Toolbox/actions/workflows/build.yml)

English | [中文](README.md)

A multi-purpose homebrew toolbox for the GTA V Switch port. It manages script mods, DLC, graphics settings, story-mode saves, radio packages, and advanced patches.

Version **v7.3.0** introduces a new interface in mist white, cobalt blue, and ink blue. The primary navigation sits across the top, and six home cards open Script mods, DLC library, Graphics, Saves and backups, Radio, and Advanced tools. It also bundles a save converter, gtav-nx save management, and reversible 4-core patch tools.

> Original script, DLC, graphics, and radio features target the legacy Switch port `0100b00b51230000`. Save conversion and gtav-nx management are independent of those mod features. Some functions still await validation on physical Switch hardware. See Known limitations below.

## Download and install

Download the latest build from [Releases](https://github.com/niceboat0/GTA5-Switch-Toolbox/releases/latest).

- **`GTA5-Switch-Toolbox-7.3.0-SD.zip`** is arranged for the SD card. Extract it at the SD card root.
- **`gta5save.nro`** can also be copied directly to `/switch/gta5save.nro` and launched from hbmenu. Full memory mode is recommended.
- **`GTA5-Switch-Toolbox-7.3.0.zip`** contains the complete source, RomFS files, tests, and build files.
- **`SHA256SUMS.txt`** contains checksums for the release files.

## Read this first

Close the game completely and keep an independent backup before writing RPF files, runtime files, or gtav-nx saves.

```text
SD:/atmosphere/contents/0100b00b51230000/romfs/update/update.rpf
SD:/atmosphere/contents/0100b00b51230000/romfs/update/update2.rpf
SD:/switch/gtav-nx/data/user/B13EBABEBABEBABE/545408A7/
```

- `update2.rpf` contains script mods and related runtime resources.
- `update.rpf` contains gameconfig and `dlclist.xml`.
- The 4-core tools also modify `exefs/main.npdm` or files under `exefs_patches`.
- Back up the entire `545408A7` folder before converting or installing a save.
- The toolbox embeds two save-conversion keys. Both keys are published with the public source and NRO and can be read by any holder. Handle converted saves and logs with care because they may contain personal save information.

The toolbox keeps fallback files such as `.gta5save.bak`, `.core4.bak`, and `.mg11.*.bak` for supported writes and attempts to roll back after a failure. Removed DLC is moved to `/switch/gta5save/trash/`. Automatic rollback does not replace an independent backup. Power loss, storage failure, or insufficient free space can still cause damage.

## Interface and controls

The native 1280×720 interface supports both controller and touch input. Chinese and English follow the system language. The top navigation switches workspaces, the list and action bar remain separate, and long confirmations and reports scroll within their panel.

| Action | Controller | Touch |
|---|---|---|
| Switch workspace | Left or right on the top bar, A to open, Down to enter content. L / R also switch pages quickly | Tap a top tab |
| Return to top | B | Tap a top tab |
| Select an item | D-pad or either stick up and down | Tap a row, swipe up or down to scroll |
| Switch list category | Up from the first row, left or right to choose, Down to return | Tap a category header |
| Use the action bar | X switches between list and actions, left or right selects, A executes | Tap a button |
| Apply content | Press A to review the confirmation, then A again to execute | Tap the primary button and confirm |
| Adjust values | ZL / ZR in graphics or advanced parameters, hold to repeat | Tap decrease or increase |
| Cancel or go back | B | Tap Cancel or Back |
| Exit | +, with confirmation when unsaved changes exist | On-screen exit control |

## Main features

### Save conversion and gtav-nx

- Converts PC Legacy, PC Enhanced, and legacy Switch story-mode saves in the forward direction.
- Put input files in `/switch/gta5save/convert/`, or select a detected game save or historical backup directly. Each input file is limited to 16 MiB.
- The conversion page reads and displays the title and completion percentage stored in the legacy save header.
- Supports slots `SGTA50000` through `SGTA50014`. The first empty slot is selected on entry, and the target slot can be changed manually.
- The preferred destination is `/switch/gtav-nx/data/user/B13EBABEBABEBABE/545408A7/`. If that directory does not exist, the toolbox uses the only other non-zero user directory.
- **Convert and install** backs up the existing body and header, then writes the selected slot. Backups are stored under `/switch/gta5save/nx-backups/`.
- **Export only** writes to `/switch/gta5save/converted/<slot>/` without changing gtav-nx data.
- **View gtav-nx saves** lists detected slots, titles, progress, and file sizes.
- Conversion and installation inspect the headers of other slots. If an old header points to another slot, **Repair mismatched slot names** can back up and correct it so the game does not report two saves with the same name.
- Exit gtav-nx before replacing a save to avoid concurrent writes from the game and the toolbox.

The built-in converter does not include the web converter's repair mode, thumbnail generation, or ZIP export. It provides forward conversion, save browsing, slot installation, and mismatched-header repair.

### Script mods

- Built-in mods, External scripts, and Restore stock are separate categories. Installation and restoration both require confirmation.
- Put external `.nsc` files in `/switch/gta5save/script/`, return to the page, and rescan.
- Conflict detection, same-name replacement, pre-write backups, and read-back verification are retained.
- Open MEGATARD and classic ragemenu with **L + D-pad down**. Open Hot Coffee with **B + D-pad right**.
- Restore stock replaces the selected script entries and does not automatically remove third-party runtime files.

### DLC library

- Installed packs support registration, PC-format conversion, HD-texture hiding, and removal. Ready to import handles discovery, conversion, validation, and registration.
- Put folders containing `dlc.rpf` under `/switch/gta5save/dlc/`, then rescan.
- GTA reads installed packs from `/atmosphere/contents/0100b00b51230000/romfs/update/switch/dlcpacks/`.
- PC-format packs are converted to Switch format during import while the source package remains unchanged.
- Inspect resources lists vehicle models, spawn names, and `_hi` pairing. Complex or restricted archives are marked as partially inspected. A resource report does not prove that a specific DLC runs reliably in game.
- Removing a DLC moves its files to `/switch/gta5save/trash/`. Restore them manually and register them again to reinstall.

### Graphics

- Presets appear by default, with stock-clock choices first.
- Fine-tuning stays in memory until Save changes is confirmed. Settings are written only to the detected game save directory.
- Imported XML files are read from `/switch/gta5save/`.
- High graphics presets require higher CPU and GPU clocks. Real frame rate and stability depend on the console, clock configuration, and game scene.

### Radio

- Installs verified Self Radio packages or paired Radio Editor outputs.
- Provides source hash checks, target content checks, backup, restore, and interruption recovery.
- The repository does not bundle the Self Radio runtime. Follow the [radio guide](docs/RADIO.zh.md) to prepare matching runtime files and validation data.

### Advanced tools and 4-core patches

- Manual gameconfig parameters, stock restoration, path checks, and read-back verification remain available.
- Parameter writes and restoration require confirmation. Reports scroll up and down, and pressing `+` does not automatically submit pending changes.
- The 4-core tools are under Advanced tools → 4-core patches and operate independently of the other advanced parameters.

## MEGATARD v1.1 Hard

MEGATARD v1.1 Hard is bundled under Script mods → Built-in mods. Installation writes to the game directory only after confirmation. Updating the NRO alone does not modify the game.

- Targets the legacy Switch port `0100b00b51230000`. Upstream identifies the build as `6e3e9b3af5746e74b615bd981080c9271bc226620`.
- The installer writes the three Hard-package scripts and the ScriptHookV-NX v1.4.1 Preview runtime files while preserving existing `subsdk4`, `runtime.ini`, plugins, and settings.
- A different custom `main.npdm` blocks installation to protect unknown permissions.
- Replaced runtime files are preserved beside their original path as `.mg11.<number>.bak`.
- Close the game completely before installation and back up `update2.rpf`, exefs, bindings, and menu settings.
- Open the menu with **L + D-pad down**. Choose **Menu Settings → Language → Chinese** to switch to Chinese. A custom hotkey takes priority.

See the [Hard installation guide](docs/MG11/how%20to%20install.txt) for the full procedure. Upstream has not completed physical Switch testing for fonts and runtime behavior.

## 4-core patches

Both files from `core4_only.zip` are built into the NRO. Open Advanced tools and switch to 4-core patches. The page remains available without `update.rpf`.

1. **Enable the fourth core** writes `main.npdm.4core.bin` (1,604 bytes) as `main.npdm`. The patch changes KernelFlags in ACID and ACI0 so the maximum core number rises from 2 to 3.
2. **Scheduler mask** uses the 29-byte IPS32 file `680ae3362fdd13a93848465cf1865e108c89ce09.ips`. It applies only to build ID `680ae3362fdd13a93848465cf1865e108c89ce09` and changes the thread masks for `gtaSched` and `ShapeTestAsyncSched`.
3. The toolbox selects `contents` or `titles` from existing files and the environment. The directory can be changed manually. It asks for confirmation and refuses to replace an unfamiliar configuration.
4. MEGATARD v1.1 Hard already enables the fourth core. If both the menu and standalone patch are desired, install the menu first. If a standalone 4-core configuration already exists, undo it first in the order below.
5. Installation stops when an IPS file with the same name exists in another patch directory. IPS files with different names can still patch the same location and require manual review.

```text
/atmosphere/titles/0100b00b51230000/exefs/main.npdm
/atmosphere/contents/0100b00b51230000/exefs/main.npdm
/atmosphere/exefs_patches/core4/680ae3362fdd13a93848465cf1865e108c89ce09.ips
```

Undo the scheduler before undoing the NPDM. Existing files are kept beside the target as `.core4.bak`, verification data as `.core4.sha256`, and temporary writes as `.core4.part`. Preserve these files after an interruption or checksum error and confirm the original state before manual recovery. The toolbox cannot detect active core usage at runtime or validate every game build automatically.

## Built-in mods

| Mod | Author | Slot |
|---|---|---|
| MEGATARD v1.1 Hard | Geekmaxxer / MEGATARD | `ragemenu` |
| Classic ragemenu, original English | maritoguionyo | `ragemenu` |
| Classic ragemenu, Simplified Chinese October 7 build | maritoguionyo | `ragemenu` |
| Hot Coffee with zombies | Je11yb0ne / CinnamonCoffee | `simple_zombies` |
| Hot Coffee without zombies | Je11yb0ne / CinnamonCoffee | `simple_zombies` |

MEGATARD and classic ragemenu share the `ragemenu` slot. The two Hot Coffee variants share the `simple_zombies` slot. Installing another variant replaces the current contents after creating a backup.

Stock scripts in `romfs/stock_scripts/` were extracted from a pristine build-2699 `update2.rpf` and use the RSC7 resource format.

## Common paths

| Path | Purpose |
|---|---|
| `/switch/gta5save/script/` | External `.nsc` scripts |
| `/switch/gta5save/dlc/` | DLC folders ready to import |
| `/switch/gta5save/convert/` | Story-mode saves ready for conversion |
| `/switch/gta5save/converted/` | Results from Export only |
| `/switch/gta5save/nx-backups/` | Backups created before gtav-nx writes |
| `/switch/gta5save/trash/` | Removed DLC storage |
| `/switch/gta5save/write_fail.log` | Write-failure diagnostics |

## Build and tests

Building requires the devkitPro A64 toolchain. The repository provides a `Makefile`.

```bash
make
```

The build output is `gta5save.nro`. GitHub Actions runs UI, navigation, save protection, converter, script, and package-backend tests, then builds the NRO with `devkitpro/devkita64`. Both the Switch build and `ui-checks` pass for `v7.3.0`.

Host-side headless tests use temporary RPF files, simulated saves, and fixtures. They do not replace physical Switch checks for fonts, performance, overclocking, or in-game compatibility.

## Known limitations

- Full physical Switch validation is still pending for converted saves, MEGATARD v1.1 Chinese glyphs, 4-core scheduling, and some write-recovery paths.
- The save converter supports forward conversion and the gtav-nx management features described above. The web converter's repair mode, thumbnails, and ZIP export are not included.
- The 4-core patch does not identify every game build automatically and cannot confirm runtime core scheduling after launch.
- Self Radio provides installation and management only. The runtime package must be obtained separately.
- Legacy script, DLC, and graphics features target `0100b00b51230000` and do not convert legacy mods for gtav-nx.

## Credits

- **[quatr3ll / quat](https://github.com/quatr3ll/gtav-recomp-save-converter)** created [gtav-recomp-save-converter](https://quatr3ll.github.io/gtav-recomp-save-converter/?target=switch), which provided the conversion flow, compatibility handling, and TU27 template base used by the built-in PC-to-Switch converter. The converter is distributed under the MIT License. The full text is preserved in [`romfs/converter/LICENSE`](romfs/converter/LICENSE).
- **[LoLrD](https://github.com/LoLrD/gtav-nx/)** created [gtav-nx](https://github.com/LoLrD/gtav-nx/). Its user directory, `545408A7` save layout, slot folders, header structure, and in-game save behavior served as the reference for native save management and slot repair.
- **[Geekmaxxer](https://github.com/Geekmaxxer)** created [MEGATARD GTA5-NX Menu](https://github.com/Geekmaxxer/GTA5NX-MG-Menu), [GTA5-NX-Tutorial](https://geekmaxxer.github.io/GTA5-NX-Tutorial/), and [RPF Radio Editor](https://github.com/Geekmaxxer/gta-radio-editor), and maintains related toolchain branches and script-writing implementations.
- **MEGATARD (@Geekmaxver)** created [ScriptHookV-NX](https://github.com/Geekmaxxer/ScriptHookV-NX), which provides the base for the MEGATARD menu and related runtime components.
- **[QuickJS-NG](https://github.com/quickjs-ng/quickjs)** provides the embeddable JavaScript runtime used by the built-in conversion core. Its license is preserved in [`vendor/quickjs/LICENSE`](vendor/quickjs/LICENSE).
- **[Je11yb0ne](https://github.com/Je11yb0ne)** and **CinnamonCoffee** provided [HotCoffee-NX](https://github.com/Je11yb0ne/HotCoffee-NX), including the Hot Coffee and zombie variants.
- **maritoguionyo** produced and distributed the classic ragemenu v13 Switch port, including the original English and Simplified Chinese releases.
- **[ShinyWasabi](https://github.com/ShinyWasabi)** created [RageMenu](https://github.com/ShinyWasabi/RageMenu), the menu base used by classic ragemenu.
- **[devkitPro](https://devkitpro.org/)** and **[switchbrew/switch-tools](https://github.com/switchbrew/switch-tools)** provide the cross-compilation toolchain and NRO packaging tools.
- Thanks to the GTA V Switch port community, the Geekmaxxer tutorial site, GBAtemp, and everyone who supplied test files, bug reports, and compatibility feedback.

Copyright and other rights in third-party components remain with their respective authors. License texts, notices, and source records are preserved in `romfs/converter/LICENSE`, `vendor/quickjs/LICENSE`, `docs/MG11/`, and `romfs/builtin_mods/megatard/`.
