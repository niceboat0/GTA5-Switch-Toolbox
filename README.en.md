# GTA5-Switch-Toolbox

Bundled MEGATARD v1.1 Hard for legacy Switch only. Reinstall from Script mods after closing the game. Includes three scripts and the matched binding and runtime. A different main.npdm blocks installation. Older version notes below are historical.

Based on ScriptHookV-NX by MEGATARD (@Geekmaxver). Original source: https://github.com/Geekmaxxer/ScriptHookV-NX


## Navigation

Choose any of the six tools on the home screen with the D-pad and A or tap its card. Use L / R to change pages, B for the top bar and Down to enter the page. From the first row press Up to reach the tabs. X switches between the list and action buttons. Scroll through long dialogs before pressing A to confirm or B to cancel.

## Advanced tools → 4-core patches

Both files from core4_only.zip are bundled. Close GTA, check the selected directory (contents for current Atmosphère or titles for legacy setups), then enable the required NPDM. MEGATARD v1.1 Hard already enables the fourth core. Install the menu first if using both. Unrecognized NPDM files are protected.
Only use the optional scheduler for build 680ae3362fdd13a93848465cf1865e108c89ce09. Review duplicate IPS files in other folders. Check the file status and relaunch GTA. Undo the scheduler before the NPDM. Preserve adjacent .core4.bak and .core4.sha256 files for recovery. No physical Switch verification or automatic game build detection.

## 7.3.0 local test build

Press B for the top menu, left/right to select a page, A to open and down to enter. Saves > Convert to NX prefers `/switch/gtav-nx/data/user/B13EBABEBABEBABE/545408A7/`, then scans other profiles if it is absent. The first empty slot is selected on entry. Before installation, existing files are backed up and headers in other slots are checked for stale references that could show the same save twice. Use View gtav-nx saves to inspect detected slots, titles, progress and file sizes. Export only writes `/switch/gta5save/converted/` without touching the game profile. The build includes keys. Back up the profile before writing. RPF edits now use verified backups. Removed DLC goes to `/switch/gta5save/trash/`. The earlier notes follow.

A multi-purpose toolbox NRO for the GTA V Switch homebrew port (Title ID `0100b00b51230000`) —
DLC management, script MOD install/restore, graphics presets and builtin mods, all in one .nro.

English | [中文](README.md)

## ⚠️ Read this first: back up update.rpf AND update2.rpf

**A backup is strongly recommended.** Any RPF write (mod install / uninstall /
stock restore / perf tuning write) carries a small risk:

```
SDcard:/atmosphere/contents/0100b00b51230000/romfs/update/update.rpf     (~900 MB)
SDcard:/atmosphere/contents/0100b00b51230000/romfs/update/update2.rpf    (~700 MB)
```

Copy **both** files somewhere safe (PC or another folder on the SD card).
Restoring them recovers everything:
- **update2.rpf**: script mods live here (script_rel.rpf)
- **update.rpf**: gameconfig (perf tuning) and dlclist.xml (DLC registration)

The in-tool "Restore stock scripts" only restores 3 script entries —
**it is not a substitute for a full backup**.

## v7.2.4 automatic DLC conversion on import

- PC-format pending packs are selectable again. Press A and confirm to copy, convert to Switch format, validate and register. The source pack stays unchanged.
- Use the discovered source directory. Invalid RPFs, conversion failures and unconverted compressed nested RPFs stop before registration. Keep failure details visible instead of replacing them immediately with scan status.
- Includes v7.2.3 write diagnostics. Host tests do not establish in-game compatibility of individual vehicle or map packs.

## v7.2.3 write failure diagnostics (console validation pending)

- A missing game save target now prompts to save in game, close the game, and Rescan, rather than blaming SD folder permissions.
- Graphics writes only target the detected game save directory. An imported SD XML file cannot serve as a fallback destination that falsely reports success.
- Check backup directory creation, complete writes, flush, close and native save commit. Failures retain pending changes and the original slot backup, with operation, stage, path, errno and commit result in the log.
- Log to `/switch/gta5save/write_fail.log`, falling back to `/gta5save-write-fail.log` if the folder is unavailable. The original report's version and exact trigger remain unconfirmed.

## Features and controls (v7.0)

Native 1280×720 interface with a fixed sidebar, overview, segmented libraries,
selection details and one action bar. Chinese and English follow the system language.
Controller and touch share the same actions. No extra UI libraries are required.

Copy `gta5save.nro` to `/switch/` and launch it from hbmenu. Choose a workspace from
Overview or the sidebar. Select an item, review its details, and confirm before writing.

| Action | Controller | Touch |
|---|---|---|
| Switch workspace | L / R | Sidebar |
| Select an item | D-pad or either stick up/down | Tap a row (selection only) |
| Change category | Up from the first row, then left/right; Down enters the list | Category header |
| Use the action bar | X, left/right, A; X or Up returns to the list | Tap a button |
| Apply selection | A, then A on the confirmation | Primary button, then Confirm |
| Adjust values | ZL / ZR in graphics fine-tuning or advanced parameters; hold to repeat | Decrease / Increase (graphics) |
| Overview / cancel | B | Overview / Cancel |
| Exit | +; unsaved changes require confirmation | — |

**Script mods:** Built-in mods, External scripts and Restore stock are separate categories.
Select a bundled mod directly to install it. Put external `.nsc` files in
`/switch/gta5save/script/` and Rescan. Existing conflict detection and read-back verification
are preserved. In-game menu: **L + D-pad down** for MEGATARD/ragemenu;
**B + D-pad right** for HotCoffee. Removing an entry does not automatically restore stock.

**DLC library:** Installed handles registration, conversion, HD-texture hiding and deletion.
Ready to import scans folders containing `dlc.rpf` under `/switch/gta5save/dlc/`.
Installed packs live under
`/atmosphere/contents/0100b00b51230000/romfs/update/switch/dlcpacks/`.
PC-format packs are labelled; press A and confirm to copy, convert automatically and register after validation.
Inspect opens the resource report.

**Graphics:** Presets open by default with stock-clock choices first. Fine-tuning changes stay
in memory until Save changes. Import XML scans `/switch/gta5save/`. High graphics require
extreme overclocking; actual performance depends on the device.

**Saves & backups:** Story saves, historical backups and the target slot are visible categories.
The conversion page shows the source filename, title and progress when those fields are present.
The confirmation shows the target path. Confirming loads and writes the selected save after
backing up the actual on-disk target. Backups within the same second use separate folders;
backup failures cancel the write. Switching slots does not immediately overwrite a save.
Writing is disabled without a readable target; create an in-game save first.

For gtav-nx, the converter scans `/switch/gtav-nx/data/user/` for a profile containing
`545408A7`. **Convert and install** writes the selected slot and keeps the old body and
header under `/switch/gta5save/nx-backups/`. **View gtav-nx saves** lists detected slots,
titles, progress and sizes. **Export only** regenerates `/switch/gta5save/converted/`
without changing the gtav-nx profile. Exit gtav-nx before installing a replacement.

**Advanced:** Manual gameconfig parameters, original defaults, diagnostics and read-back verification.
Writes and restoration require confirmation. Reports scroll with Up/Down.
Exiting with + does not automatically write unsaved changes.

## Builtin mods (romfs/builtin_mods/)

| Mod | Author | Slot |
|---|---|---|
| MEGATARD v1.1 | Geekmaxxer | ragemenu |
| Classic ragemenu v13 (ZH) | maritoguionyo | ragemenu (mutually exclusive with the above) |
| Hot Coffee + Zombies | Je11yb0ne/CinnamonCoffee | simple_zombies |
| Hot Coffee (no zombies) | Je11yb0ne/CinnamonCoffee | simple_zombies (mutually exclusive with the above) |

Stock scripts (romfs/stock_scripts/) were extracted from a pristine build-2699
update2.rpf, in RSC7 resource format.

## Build

Requires the devkitPro A64 toolchain:

```bash
make
```

Produces `gta5save.nro`; copy it to `/switch/gta5save.nro` on the SD card and launch
from hbmenu.

## Credits

- **[Geekmaxxer](https://github.com/Geekmaxxer)** — [MEGATARD GTA5-NX Menu SDK](https://github.com/Geekmaxxer/GTA5NX-MG-Menu)
  (author of MEGATARD v1.0.5), the [GTA5-NX-Tutorial](https://geekmaxxer.github.io/GTA5-NX-Tutorial/)
  site, and [RPF Radio Editor](https://github.com/Geekmaxxer/gta-radio-editor)
- **[Je11yb0ne](https://github.com/Je11yb0ne)** — [HotCoffee-NX](https://github.com/Je11yb0ne/HotCoffee-NX)
  (the Switch port of CinnamonCoffee, with and without zombies)
- **maritoguionyo** — the classic ragemenu v13 Switch port (no public repo, Discord release)
- **[ShinyWasabi](https://github.com/ShinyWasabi)** — [RageMenu](https://github.com/ShinyWasabi/RageMenu)
  (the menu base the classic ragemenu was built on)
- The GTA V Switch port community (Geekmaxxer's tutorial site, GBAtemp)

## v7.1 radio and mod update

MEGATARD v1.0.5 is bundled; v7.2.2 restores its disabled Chinese language option and translation dispatch. Classic ragemenu (original English) by **maritoguionyo** is also bundled from the user-supplied file. Installing either classic version replaces the shared menu/loader and restores stock shop_controller, removing the corresponding MEGATARD replacement.

The new Radio workspace installs verified Self Radio packages or paired Radio Editor outputs, with backups, restore and interruption recovery. **The Self Radio runtime is not bundled**: the author's v1.1 download folder was empty when checked. Obtain its matching HARD runtime and release-verification.json separately; use tools/export_package.py to prepare it. See docs/RADIO.zh.md for paths and commands. This build requires console testing.

## v7.2 navigation and DLC loading

Swipe lists and detailed reports. Taps activate once on release; dragging or adding a second finger cancels the tap. Press Left or B to focus the sidebar, Up/Down to choose a page, and Right or A to open it. B from the sidebar returns to Overview. Both sticks and the D-pad work; L/R shortcuts remain available. Page changes use a short 160 ms fade and offset while input remains active.

DLC folders load in bounded batches, with cached reentry and visible-item resource probes. Rescan after changing files externally. Inspect lists vehicle model/spawn names and checks each base/_hi pair for installed or import-source packs. It reads directory data and necessary nested containers instead of loading whole DLC archives. Partial inspection is explicitly reported; names and pairing do not prove in-game compatibility.

## v7.2.1 stick and sidebar focus

Stick activation dead zone increases from 4000 to 12000, with release hysteresis at 8000 and dominant-axis filtering. Holding waits 450 ms before repeating at 180 ms intervals; both sticks follow the same rule. B still enters the sidebar and A still opens a page, retaining sidebar focus. Press Right explicitly to enter the content area. Pressing A on the active page does not reload it.

## v7.2.2 MEGATARD Chinese restoration

Reinstall **MEGATARD v1.0.5 (Chinese restored)** from Script mods > Built-in mods, then restart the game. Open the menu with **L + D-pad down**, choose **Settings > Language > Chinese / 简体中文**, and press **A** to apply and save.

This reproducible bytecode patch reuses the Chinese translations retained in the original v1.0.5 file. It appends Chinese as language ID 6, preserves the six existing IDs, and extends the original persistence bounds. All 39 language checks pass with captured drawing/stat fixtures; console rendering and actual game persistence remain unverified. See [patch details and hashes](docs/MEGATARD.zh.md).
