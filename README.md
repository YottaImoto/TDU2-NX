<div align="center">

# TDU2-NX

### Xbox 360 static recompilation of Test Drive Unlimited 2 for Nintendo Switch

The Xbox 360 release of **Test Drive Unlimited 2**, lifted instruction by instruction to C++ with
[ReXGlue](https://github.com/rexglue/rexglue-sdk) and running natively on the Switch, drawn by the Renut renderer on
deko3d.

![Switch](https://img.shields.io/badge/Nintendo%20Switch-homebrew-E60012?logo=nintendoswitch&logoColor=white)
![Xbox 360](https://img.shields.io/badge/Xbox%20360-recompiled-107C10?logo=xbox&logoColor=white)
![deko3d](https://img.shields.io/badge/GPU-deko3d-5C2D91)
![Version](https://img.shields.io/badge/version-1.0.0-blue)
![Status](https://img.shields.io/badge/status-playable-brightgreen)

[Features](#-features) · [Status](#-status) · [Performance](#-performance) · [Your copy of the game](#-your-copy-of-the-game) · [Installing](#-installing) · [Controls](#-controls) · [Building](#%EF%B8%8F-building) · [Credits](#-credits) · [Legal](#%EF%B8%8F-legal)

</div>

---

> [!IMPORTANT]
> **No game data is included.** You need your own copy of the Xbox 360 game. The recompiled code and the shader
> packages are made from it.

## ✨ Features

- **Native code**: the retail executables (`default.xex` + `TestDrive2_DLL.xex`) recompiled to AArch64 with ReXGlue on
  its Switch SDK (devkitA64, libnx), built with **PGO + LTO**, `SASRT_HOT_IN_PLACE`, and 4-core support (`mask 0xF` via
  4-core Sphaira forwarder).
- **Native renderer**: the game's Direct3D 9 calls drawn by Renut on **deko3d**, the Switch's low-level Maxwell GPU
  API, with all shaders and predicted variants precompiled ahead of time (`deko3d_shaders.bin`,
  `deko3d_shaders.bin.idx`, `pipeline_list.bin` — `0` runtime `uam` compiles) and a 16,384-entry fast pipeline cache.
- **Hand-written ARM64 / NEON CPU natives** (`app/src/tdu2_dll_natives.h`, `app/src/tdu2_hot_natives2.h` — covering
  **42%+** of all guest CPU execution): XDK LZX decompression (`LDI::DecodeAlignedBlock` / `DecodeVerbatimBlock`), Eden
  `edRender` command buffer dispatcher, `RenderStateCache::FlushDirtyShaderConstants`, `SphereInFrustum` / `Mat4x4`,
  MS-ADPCM & VMX audio mixers, and CRT bulk routines.
- **Internal TDU2 graphics & render-rate tuning** (`app/src/tdu2_gfx_tweaks.h`): staggered update cadence for secondary
  passes (`ENVMAP_*` / `SKYENVMAP` every 3 frames, `NOISE`/`OCEAN_NMAP` & `REFLECT 2D` every 2 frames), full-rate 100%
  shadows every frame (`0.88×` distance, zero flicker), frame-cap-aware dynamic world LOD (`g_edRender` `1.25–1.60`),
  and perspective micro-object screen-area culling (`tdu2_min_screen_size = 0.0065` beyond 25 m).
- **Unlocked 60 FPS support (1× normal physics)**: defaults to rock-solid `30 fps`, with live switching to `60 fps` (or
  `40` / `45` / `Off`) in the in-game menu or `tdu2.toml`.
- **Fast open-world Ibiza streaming & audio**: `HostPathFile::ReadSync` range-cache priority fix (192 MB RAM cache for
  64 KB `bigfile1.big` zone rereads), 384 MB GPU stream cache, 256 MB pre-allocated `deko3d` image pool, and 96 MB XMA
  decoded-frame cache (`0` silent audio gaps).

## 📊 Status

| Area | State |
| --- | --- |
| Boot, menus & intro | ✅ Work on the console |
| Gameplay | ✅ Playable: open-world Ibiza, houses/avatars, driving & cockpit cameras, full right-stick camera, saves and loads |
| Rendering | ✅ Correct 3D picture at native 720p; `0` runtime shader compiles; full-rate flicker-free shadows |
| Audio and music | ✅ Works; 96 MB XMA frame cache + native ARM64/NEON audio mixers (`0` dropouts) |
| Performance | ✅ **25.3–28.6 fps** at 100% stock handheld; **locked 30 fps** at `1224/460.8/1600`; **50–60 fps** unlocked with OC |
| Loading & streaming | ✅ Smooth open-world streaming (192 MB I/O range cache + 384 MB GPU stream cache + 256 MB image pool) |

## 🚀 Performance

Measured on real Nintendo Switch hardware (Mariko, 4-core Sphaira forwarder) driving through dense open-world Ibiza:

| Profile | Clocks (CPU / GPU / RAM) | Target | Resolution | Measured FPS (Ibiza) | 1% Low | Render (Core 1) | GPU Time | Notes |
| --- | --- | --- | --- | --- | --- | --- | --- | --- |
| **Stock Handheld** | `1020 / 384 / 1331 MHz` | 30 fps | 720p (DR 684–720p) | **25.3 – 28.6 fps** (~26.7 avg) | 15 – 18.6 fps | 26.2 – 35.1 ms | 26.7 – 29.3 ms | Playable at 100% stock clocks (~27.5–29.5 fps without logs) |
| **Recommended (30 fps)** | **`1224 / 460.8 / 1600 MHz`** | **30 fps** | **Native 720p** | **29.4 – 30.0 fps** (29.8 avg) | **18.9 – 22.0 fps** | **22.5 – 30.7 ms** | **22.6 – 24.6 ms** | **Locked 30 fps, ~9 ms GPU headroom, zero 100 ms hitches** |
| **Overclock (60 fps)** | `1963 / 768 / 2200 MHz` | 60 fps | Native 720p | **50.3 – 59.6 fps** (~53 avg) | 31 – 44 fps | 13.5 – 19.1 ms | 14.1 – 16.1 ms | GPU already under 16.67 ms; ~53–60 fps without logs |
| **Locked 60 fps (Est.)** | `~2295 / 844 / 2131+ MHz` | 60 fps | Native 720p | **~60.0 fps** | ~45+ fps | <15 ms | <14 ms | Estimated OC target for locked 60.0 fps in dense city |

> [!TIP]
> For **locked 30 fps** at native 720p in handheld mode, use **`1224 MHz CPU / 460.8 MHz GPU / 1600 MHz RAM`** together
> with a **4-core Sphaira forwarder**. Measurements above were recorded with diagnostic telemetry active; release
> `tdu2.toml` disables logging for an extra ~1–2 ms (~2–4 fps) of headroom. For **60 fps** with higher overclock, set
> `frame_cap = "60"` in `tdu2.toml` or switch it live in the in-game menu.

## 💿 Your copy of the game

The recompiled code is made from one build of the game, and the game's data sections are loaded from your executables at
start, so both must be the same build:

| | |
| --- | --- |
| Title ID | `49470804` |
| Media ID | `354638BE` |

Dumps of other regions work when their executables (`default.xex` / `TestDrive2_DLL.xex`) match this build.

## 📦 Installing

You need a Switch with custom firmware (Atmosphère).

1. Extract `TDU2-NX-1.0.0.zip` from [Releases](https://github.com/YottaImoto/TDU2-NX/releases) to the root of your SD
   card. It provides `sdmc:/switch/tdu2-nx/` with `tdu2-nx.nro`, `tdu2.toml` (optional: all 281 optimized defaults are
   built into the NRO), and the precompiled shader & pipeline caches (`deko3d_shaders.bin`, `deko3d_shaders.bin.idx`,
   `pipeline_list.bin`).
2. Copy the extracted files from your Xbox 360 copy of *Test Drive Unlimited 2* (`default.xex`, `TestDrive2_DLL.xex`,
   `bigfile0.big`, `bigfile1.big`, etc.) into `sdmc:/switch/tdu2-nx/game_root/`.
3. Launch **Test Drive Unlimited 2** through a **4-core Sphaira forwarder** (recommended — unlocks all 4 CPU cores and
   full RAM). **Album/applet mode is not supported.**

```text
sdmc:/switch/tdu2-nx/
├── tdu2-nx.nro
├── tdu2.toml
├── deko3d_shaders.bin
├── deko3d_shaders.bin.idx
├── pipeline_list.bin
└── game_root/
    ├── default.xex
    ├── TestDrive2_DLL.xex
    ├── bigfile0.big
    ├── bigfile1.big
    └── ...
```

Useful settings in `tdu2.toml` (all defaults are compiled into `tdu2-nx.nro`):
- `frame_cap = "30"` — set to `"60"` (or `"45"` / `"Off"`) for unlocked frame rates on overclocked hardware.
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
| `A + B + X + Y + L + R` | Open the port's menu (**Display**, **Controls**, **Buttons**, **System**, **Achievements**); `+` closes it |
| `ZL + ZR + Right` | Achievements list (press again to close) |
| `L + R + ZR` | Switch controller applet (connect or reorder controllers) |

## 🛠️ Building

Windows with WSL (Ubuntu), Docker with the `devkitpro/devkita64` image, Python 3, Rust (for fast offline shader
extraction), and your own copy of the game.

1. Place `default.xex` and `TestDrive2_DLL.xex` in `app/assets/` (referenced by `app/renut_manifest.toml`).
2. Generate and post-process the recompiled code (`tools/apply_tdu2_natives.py` injects the ARM64/NEON natives and
   graphics/render-rate hooks cleanly without breaking PGO profiles).
3. Extract and precompile the Xenos shaders (`tools/tdu2_shader_extract`, XenosRecomp, SPIRV-Cross, and patched `uam`)
   into `deko3d_glsl_switch.cpp`, `shader_cache_switch.cpp`, and the DKSH cache `deko3d_shaders.bin`.
4. Build the Switch NRO with `devkitpro/devkita64` (2-stage PGO + LTO using real-hardware profiles in `pgo-inplace/`).

The renderer, SDK, and optimization pipeline are documented in [docs/](docs/) ([docs/building.md](docs/building.md)).

## 🙏 Credits

- **Eden Games and Atari** — creators of *Test Drive Unlimited 2* (2011). This is an unofficial, fan-made port with no
  affiliation.
- **YottaImoto** — TDU2-NX port.
- **[ChanseyIsTheBest](https://github.com/ChanseyIsTheBest/renut_nx_ultimate_base)** — `renut_nx_ultimate_base` and the
  sibling Xbox 360 Switch ports (`banjo-nx`, `katamari-nx`, `sa2-nx`, `sasrt-nx`, `blur-nx`, `kameo-nx`, `halo3-nx`,
  `vivapinata-nx`, `rr6-nx`, `pgr3-nx`, `pgr4-nx`, ...).
- **[Tom Clay](https://github.com/rexglue/rexglue-sdk)** — the ReXGlue SDK, built on the work of the
  **[Xenia](https://xenia.jp)** team.
- **[masterspike52](https://github.com/masterspike52/reNut)** — reNut's Direct3D-level renderer.
- **[LoLrD](https://github.com/LoLrD/gtav-nx)** (`gtav-nx`) and **[KazekiKitten](https://github.com/KazekiKitten/fh1-nx)**
  (`fh1-nx`) — open-world Switch render-rate, pacing, and screen-area culling inspiration.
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
