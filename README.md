<div align="center">

# TDU2-NX

### Xbox 360 static recompilation of Test Drive Unlimited 2 for Nintendo Switch

The Xbox 360 release of **Test Drive Unlimited 2** (Title Update / Mandatory 04), lifted instruction by instruction to
C++ with [ReXGlue](https://github.com/rexglue/rexglue-sdk) and running natively on the Switch, drawn by the Renut
renderer on deko3d.

![Switch](https://img.shields.io/badge/Nintendo%20Switch-homebrew-E60012?logo=nintendoswitch&logoColor=white)
![Xbox 360](https://img.shields.io/badge/Xbox%20360-recompiled-107C10?logo=xbox&logoColor=white)
![deko3d](https://img.shields.io/badge/GPU-deko3d-5C2D91)
![Version](https://img.shields.io/badge/version-1.1.1-blue)
![Status](https://img.shields.io/badge/status-playable-brightgreen)

[Features](#-features) · [Status](#-status) · [Performance](#-performance) · [Your copy of the game](#-your-copy-of-the-game) · [Installing](#-installing) · [DLC](#-installing-dlc) · [Controls](#-controls) · [Building](#%EF%B8%8F-building) · [Credits](#-credits) · [Legal](#%EF%B8%8F-legal)

</div>

---

> [!IMPORTANT]
> **No game data is included.** You need your own copy of the Xbox 360 game. Base disc-only dumps work out of the box
> (converted to Mandatory 04 in memory at load). The recompiled code and the shader packages are made from it.

## ✨ Features

- **Native code (Mandatory 04 + Disc-Only Auto-Conversion + 27 DLCs)**: retail `default.xex` + **Mandatory 04**
  `TestDrive2_DLL.xex` recompiled to AArch64 with ReXGlue on its Switch SDK (devkitA64, libnx), built with **PGO +
  LTO**, `SASRT_HOT_IN_PLACE`, and 4-core support (`mask 0xF` via 4-core Sphaira forwarder).
  - **Works with base disc dumps (no Mandatory 04 download required):** starting in **v1.1.1**, if `game_root/` has
    the original 2010 disc `TestDrive2_DLL.xex` (`v3`, Media ID `354638BE`), the NRO automatically converts it to
    Mandatory 04 in memory at load time (~0.1 s, verified by XXH3-64 before and after).
  - Compact **40.4 MB** NRO (down from 112 MB in 1.0.0) with full support for all 27 Xbox 360 STFS DLC packages
    (`sdmc:/switch/tdu2-nx/dlc/`) and automatic fallbacks when Mandatory 03 (Bike Pack) assets are not installed.
- **Native renderer (`renut_nx_ultimate_base` sync)**: Direct3D 9 calls drawn by Renut on **deko3d** with zstd
  dictionary-compressed DKSH shader caches (`deko3d_shaders.bin`, `deko3d_shaders.bin.idx`, `pipeline_list.bin` — `0`
  runtime `uam` compiles), `renut_state_objects = 2`, fast draw/render-thread paths, and **SMAA / FXAA / CMAA2 / TAA /
  FSR 3.1 / LSFG / dynamic frame generation**.
- **Community visual, audio & UI improvements by Anthème**:
  - Native overscan **Screen Zoom** (`tdu2_screen_zoom`, horizontal/vertical offset, hidden-border skip, and shadow
    pattern fix) drawn at native resolution rather than stretched.
  - **GapFiller** audio anti-crackling smoothing (`audio_switch_frames_in_queue = 16`) when FPS dips.
  - **Shader fixes** (`app/src/tdu2_shader_fixes.h`): eliminates dark flickering roadside grass, fixes shadow mask edge
    halos, smooths distant foliage shimmer, and improves motion blur sampling.
  - **Post-PS anti-aliasing** (`banjo_renut_smaa_also_after_ps`) enabling SMAA, FXAA, CMAA2, TAA, and FSR 3.1 properly
    in TDU2.
  - **Expanded TDU2 graphics settings** (`app/src/tdu2_menu_rows.h`, EN / FR / RU) integrated into the reworked **5-tab
    live-preview menu** (**Graphics**, **Controls**, **Game**, **System**, **Achievements**).
- **Hand-written ARM64 / NEON CPU natives** (`app/src/tdu2_dll_natives.h`, `app/src/tdu2_hot_natives2.h` — covering
  **42%+** of all guest CPU execution): XDK LZX decompression (`LDI::DecodeAlignedBlock` / `DecodeVerbatimBlock`), Eden
  `edRender` command buffer dispatcher, `RenderStateCache::FlushDirtyShaderConstants`, `SphereInFrustum` / `Mat4x4`,
  MS-ADPCM & VMX audio mixers, and CRT bulk routines.
- **Internal TDU2 graphics & render-rate tuning** (`app/src/tdu2_gfx_tweaks.h`): staggered update cadence for secondary
  passes (`ENVMAP_*` / `SKYENVMAP`, `NOISE`/`OCEAN_NMAP`, `REFLECT 2D`), full-rate flicker-free shadows every frame
  (`0.88×` distance), frame-cap-aware dynamic world LOD (`1.25–1.60`), and perspective micro-object screen-area culling
  (`tdu2_min_screen_size = 0.0065` beyond 25 m).
- **Unlocked 60 FPS support (1× normal physics)**: defaults to rock-solid `30 fps`, with live switching to `60 fps` (or
  `40` / `45` / `Off`) in the in-game menu or `tdu2.toml`.
- **Fast open-world Ibiza streaming & audio**: `HostPathFile::ReadSync` range-cache priority fix (192 MB RAM cache for
  64 KB `bigfile1.big` zone rereads), 384 MB GPU stream cache, 256 MB pre-allocated `deko3d` image pool, and 96 MB XMA
  decoded-frame cache (`0` silent audio gaps).

## 📊 Status

| Area | State |
| --- | --- |
| Boot, menus & intro | ✅ Work on the console (with custom Switch homebrew icon) |
| Gameplay | ✅ Playable: open-world Ibiza & Oahu, houses/avatars, driving & cockpit cameras, full right-stick camera, saves and loads |
| DLC & Title Updates | ✅ Built on **Mandatory 04**; supports all **27 DLC** packages in `dlc/` (Mandatory 03 optional via automatic fallbacks) |
| Rendering | ✅ Correct 3D picture at native 720p; `0` runtime shader compiles; flicker-free shadows, grass, water, and tire skidmarks; SMAA/CMAA2/TAA/FSR 3.1/LSFG |
| Audio and music | ✅ Works; 96 MB XMA frame cache + native ARM64/NEON mixers + GapFiller anti-crackling (`0` dropouts) |
| Performance | ✅ **Locked 30.0 fps** (`1% low 25.1–26.7 fps`) at `1224/460.8/1600`; **~26–29 fps** at stock handheld; **50–60 fps** unlocked with OC |
| Loading & streaming | ✅ Smooth open-world streaming (192 MB I/O range cache + 384 MB GPU stream cache + 256 MB image pool) |

## 🚀 Performance

Measured on real Nintendo Switch hardware (Mariko, 4-core Sphaira forwarder) driving through dense open-world Ibiza:

| Profile | Clocks (CPU / GPU / RAM) | Target | Resolution | Measured FPS (Ibiza) | 1% Low | Render (Core 1) | GPU Time | Notes |
| --- | --- | --- | --- | --- | --- | --- | --- | --- |
| **Stock Handheld** | `1020 / 384 / 1331 MHz` | 30 fps | 720p (DR 684–720p) | **25.3 – 28.6 fps** (~26.7 avg) | 15 – 18.6 fps | 26.2 – 35.1 ms | 26.7 – 29.3 ms | Playable at 100% stock clocks (~27.5–29.5 fps without logs) |
| **Recommended (v1.1.0, 30 fps)** | **`1224 / 460.8 / 1600 MHz`** | **30 fps** | **Native 720p + SMAA** | **29.98 – 30.02 fps** (30.0 avg) | **25.1 – 26.7 fps** | **12.8 – 14.6 ms** | **21.2 – 24.0 ms** | **Rock-solid locked 30 fps, ~9–12 ms GPU headroom, ~2× lower CPU render time vs v1.0.0** |
| **Overclock (60 fps)** | `1963 / 768 / 2200 MHz` | 60 fps | Native 720p | **50.3 – 59.6 fps** (~53 avg) | 31 – 44 fps | 13.5 – 19.1 ms | 14.1 – 16.1 ms | GPU already under 16.67 ms; higher headroom in v1.1.0 |
| **Locked 60 fps (Est.)** | `~2295 / 844 / 2131+ MHz` | 60 fps | Native 720p | **~60.0 fps** | ~45+ fps | <12 ms | <14 ms | Estimated OC target for locked 60.0 fps in dense city |

> [!TIP]
> For **locked 30 fps** at native 720p with SMAA in handheld mode, use **`1224 MHz CPU / 460.8 MHz GPU / 1600 MHz RAM`**
> together with a **4-core Sphaira forwarder**. Measurements above were recorded with diagnostic telemetry active;
> release `tdu2.toml` disables logging for extra headroom. For **60 fps** with higher overclock, set `frame_cap = "60"`
> in `tdu2.toml` or switch it live in the in-game menu.

## 💿 Your copy of the game

The recompiled code is built from **Mandatory 04**, and the port supports **both** base disc-only dumps and Mandatory
04 dumps:

| | |
| --- | --- |
| Title ID | `49470804` |
| Media ID (base disc) | `354638BE` |
| `default.xex` | Retail base disc executable |
| `TestDrive2_DLL.xex` | **Either** original 2010 disc (`v3`, `16,957,440` B — converted automatically in memory at load) **or** **Mandatory 04** (`v0x100`, `2012-06-14`, `17,252,352` B) |

> [!NOTE]
> You do **not** need to hunt down Mandatory 04 if you only have a base disc dump: **v1.1.1** embeds a compact zstd
> delta patch that upgrades your original 2010 `TestDrive2_DLL.xex` to Mandatory 04 in RAM on startup (it only applies
> when the input image matches the exact XXH3-64 hash of the retail disc executable). Mandatory 03 (Bike Pack) and all
> other DLCs are optional.

## 📦 Installing

You need a Switch with custom firmware (Atmosphère).

1. Extract `TDU2-NX-1.1.1.zip` from [Releases](https://github.com/YottaImoto/TDU2-NX/releases) to the root of your SD
   card. It creates `sdmc:/switch/tdu2-nx/` with `tdu2-nx.nro`, `tdu2.toml`, and the precompiled shader & pipeline
   caches (`deko3d_shaders.bin`, `deko3d_shaders.bin.idx`, `pipeline_list.bin`).
2. Copy the extracted files from your Xbox 360 copy of *Test Drive Unlimited 2* (`default.xex`, `TestDrive2_DLL.xex`,
   `bigfile0.big`, `bigfile1.big`, etc.) into `sdmc:/switch/tdu2-nx/game_root/`. Both the original 2010 disc
   `TestDrive2_DLL.xex` and the Mandatory 04 `TestDrive2_DLL.xex` work out of the box.
3. *(Optional)* Add Xbox 360 DLCs — see [Installing DLC](#-installing-dlc) below.
4. Launch **Test Drive Unlimited 2** through a **4-core Sphaira forwarder** (recommended — unlocks all 4 CPU cores and
   full RAM). **Album/applet mode is not supported.**

```text
sdmc:/switch/tdu2-nx/
├── tdu2-nx.nro
├── tdu2.toml
├── deko3d_shaders.bin
├── deko3d_shaders.bin.idx
├── pipeline_list.bin
├── dlc/                         (optional: Xbox 360 STFS DLC containers)
│   └── ...
└── game_root/
    ├── default.xex
    ├── TestDrive2_DLL.xex       (2010 retail disc OR Mandatory 04)
    ├── bigfile0.big
    ├── bigfile1.big
    └── ...
```

## 🧩 Installing DLC

All 27 official Xbox 360 DLC packages for *Test Drive Unlimited 2* (Exploration Pack, Mandatory 01–04 / Bike Pack,
Casino Online, car & preorder packs, etc.) are supported and read directly in place without unpacking.

### How to install
1. Create the folder `sdmc:/switch/tdu2-nx/dlc/` on your SD card (the port also creates it automatically on first
   launch).
2. Copy your Xbox 360 **STFS DLC container files** into `sdmc:/switch/tdu2-nx/dlc/`.
   - **Do NOT extract/unpack the DLC packages.** Keep them as original Xbox 360 STFS files (`LIVE` / `PIRS` / `CON `
     containers, content type `00000002`, Title ID `49470804` — usually long hex filenames with no extension, such as
     `1D9B56...` or `E29E...`). Unpacked `.big`/`.bnk` files placed in `dlc/` will be ignored.
   - **Both flat files and Xbox 360 folder trees work:** the scanner walks subfolders recursively, so you can drop the
     STFS files directly into `dlc/` **or** keep their original Xbox 360 `Content/0000000000000000/49470804/00000002/`
     subfolder layout.
3. Launch the game normally. On startup, the port automatically registers every valid `49470804` DLC package in place
   — **nothing is copied or unpacked**, so your SD card space is not duplicated (only small `.header` files are written
   to user data).

```text
sdmc:/switch/tdu2-nx/dlc/
├── 0123456789ABCDEF...          (flat STFS DLC file — works)
├── Exploration_Pack/
│   └── 49470804/
│       └── 00000002/
│           └── FEDCBA987654...  (nested Xbox 360 layout — also works)
└── ...
```

### Good to know
- **DLCs are completely optional:** if `dlc/` is empty (or if you install some DLCs without Mandatory 03 / Bike Pack),
  the game still runs cleanly with built-in fallbacks for bike shaders, tire skidmarks, and braking physics.
- **No need to replace `TestDrive2_DLL.xex` when adding DLCs:** if a Mandatory 01/02/03/04 DLC container is placed in
  `dlc/`, the port mounts its data while keeping the Mandatory 04 executable code consistent.
- **Custom DLC folder or disabling DLCs** in `tdu2.toml`:
  - `renut_dlc_folder = "dlc"` — relative to `tdu2-nx.nro`, or an absolute path such as `"sdmc:/tdu2_dlc"`.
  - `deadpool_dlc_enabled = false` — temporarily disables loading all DLC packages without deleting them.
- **Verifying DLC load:** enable `log_level = "info"` and `log_file_writer = true` in `tdu2.toml` and check
  `logs/renut_*.log` for `DLC: N package(s) read in place from ...`.

Useful settings in `tdu2.toml` (all defaults are compiled into `tdu2-nx.nro`, and most can be adjusted live in the
in-game menu):
- `frame_cap = "30"` — set to `"60"` (or `"45"` / `"Off"`) for unlocked frame rates on overclocked hardware.
- `renut_aa_handheld = "SMAA"` — choose `"Off"`, `"FXAA"`, `"SMAA"`, `"CMAA2"`, or `"TAA"`.
- `tdu2_screen_zoom = 1.0` — native overscan screen zoom (`1.0125`–`1.125`, e.g. `1.05` for 105% handheld zoom).
- `banjo_show_fps = true` — on-screen FPS counter.
- `user_language = 1` — game language (`1` = English).
- `input_xbox_layout = false` — Nintendo Switch A/B/X/Y labels (`true` maps by Xbox physical position).
- `tdu2_render_lod_scale = 1.25` / `tdu2_render_lod_max = 1.60` — base and dynamic upper world LOD scale (`1.0` = Xbox 360 stock).
- `tdu2_min_screen_size = 0.0065` — distant micro-object culling threshold beyond 25 m (`0.0` = off).
- `tdu2_shadow_dist_scale = 0.88` / `tdu2_shadow_res_scale = 0.67` — shadow cascade distance and resolution (`1.0` = stock).
- `tdu2_envmap_every = 3` / `tdu2_ocean_every = 2` / `tdu2_reflect_2d_every = 2` — staggered pass update cadence (`1` = every frame).
- `log_level = "info"` with `log_file_writer = true` — writes diagnostic logs to `logs/` for bug reports (off by default in release).

## 🎮 Controls

The game's buttons follow the Nintendo Switch layout by default (set `input_xbox_layout = true` in `tdu2.toml` to use
Xbox physical positions instead). Port shortcuts:

| Buttons | Action |
| --- | --- |
| `A + B + X + Y + L + R` | Open the port's live-preview menu (**Graphics**, **Controls**, **Game**, **System**, **Achievements**); `+` closes it |
| `ZL + ZR + Right` | Achievements list (press again to close) |
| `L + R + ZR` | Switch controller applet (connect or reorder controllers) |

## 🛠️ Building

Windows with WSL (Ubuntu), Docker with the `devkitpro/devkita64` image, Python 3, Rust (for fast offline shader
extraction), and your own copy of the game (with Mandatory 04 `TestDrive2_DLL.xex`).

1. Place `default.xex` and Mandatory 04 `TestDrive2_DLL.xex` in `app/assets/` (referenced by `app/renut_manifest.toml`).
   *(Optional, to enable disc-only auto-conversion in the NRO)*: place your 2010 retail `TestDrive2_DLL.xex` in
   `out/base_2010_backup/TestDrive2_DLL.xex` and run `python tools/tdu2_make_m04_patch.py` to generate
   `out/tdu2_m04_patch.bin`.
2. Generate and post-process the recompiled code (`tools/apply_tdu2_natives.py` injects the ARM64/NEON natives,
   graphics/render-rate hooks, and Mandatory 03 optional fallbacks cleanly without breaking PGO profiles).
3. Extract and precompile the Xenos shaders (`tools/tdu2_shader_extract`, XenosRecomp, SPIRV-Cross, and patched `uam`)
   into `deko3d_glsl_switch.cpp`, `shader_cache_switch.cpp`, and the v2 zstd DKSH cache `deko3d_shaders.bin`.
4. Build the Switch NRO with `devkitpro/devkita64` (2-stage PGO + LTO using real-hardware profiles in `pgo-inplace/`).

The renderer, SDK, and optimization pipeline are documented in [docs/](docs/) ([docs/building.md](docs/building.md)).

## 🙏 Credits

- **Eden Games and Atari** — creators of *Test Drive Unlimited 2* (2011). This is an unofficial, fan-made port with no
  affiliation.
- **YottaImoto** — TDU2-NX port.
- **Anthème** — special thanks for the huge set of v1.1.0 handheld improvements: native overscan Screen Zoom, audio
  anti-crackling (`GapFiller`), roadside grass / shadow / foliage / motion-blur shader fixes, post-PS anti-aliasing
  enablement, expanded in-game TDU2 graphics settings, and the 5-tab menu layout proposal.
- **[ChanseyIsTheBest](https://github.com/ChanseyIsTheBest/renut_nx_ultimate_base)** — `renut_nx_ultimate_base` and the
  sibling Xbox 360 Switch ports (`banjo-nx`, `katamari-nx`, `sa2-nx`, `sasrt-nx`, `blur-nx`, `kameo-nx`, `halo3-nx`,
  `vivapinata-nx`, `rr6-nx`, `pgr3-nx`, `pgr4-nx`, ...).
- **[Tom Clay](https://github.com/rexglue/rexglue-sdk)** — the ReXGlue SDK, built on the work of the
  **[Xenia](https://xenia.jp)** team.
- **[masterspike52](https://github.com/masterspike52/reNut)** — reNut's Direct3D-level renderer.
- **masagrator** — FSR 3.1 Switch optimizations and render-thread / CPU optimizations in `renut_nx_ultimate_base`.
- **youlaX** — dynamic frame generation in `renut_nx_ultimate_base`.
- **[LoLrD](https://github.com/LoLrD/gtav-nx)** (`gtav-nx`) and **[KazekiKitten](https://github.com/KazekiKitten/fh1-nx)**
  (`fh1-nx`) — open-world Switch render-rate, pacing, screen-area culling, and LSFG optimizations.
- **[StevensND](https://github.com/StevensND/nfsmw-nx)** — `nfsmw-nx`: the Switch layer of the SDK and profiling tools.
- **[nebadasSwifty](https://github.com/nebadasSwifty/masseffect-nx)** — `masseffect-nx`.
- **[hedge-dev](https://github.com/hedge-dev/XenosRecomp)** — XenosRecomp, the Xenos shader translator.
- **[renderbag](https://github.com/renderbag/plume)** — plume; **[fincs](https://github.com/fincs)** —
  [deko3d](https://github.com/devkitPro/deko3d) and [uam](https://github.com/devkitPro/uam).
- **[devkitPro](https://devkitpro.org) and [switchbrew](https://github.com/switchbrew/libnx)** — devkitA64 and libnx.
- **[KhronosGroup](https://github.com/KhronosGroup/SPIRV-Cross)** — SPIRV-Cross.

## ⚖️ Legal

Unofficial fan project with no affiliation to Eden Games, Atari, Microsoft, or Nintendo. *Test Drive Unlimited 2* is a
trademark of its respective owners. You must provide your own legally obtained copy of the game; this repository
contains no game files and no code generated from the game. Running homebrew requires custom firmware, which violates
Nintendo's terms and can get a console banned.

The port code is provided under the GPL-3.0 license, like the ports it builds on; the SDK retains its BSD-3-Clause
license.
