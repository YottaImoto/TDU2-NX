<h1 align="center">TDU2-NX</h1>

<p align="center">
  <strong>Test Drive Unlimited 2 (Xbox 360) static recompilation port for Nintendo Switch</strong><br/>
  Version <code>1.0.0</code> &bull; Author: <strong>YottaImoto</strong>
</p>

> [!IMPORTANT]
> This repository contains **no copyrighted game assets, `.xex` binaries, or recompiled game code**. You must supply your own legally dumped copy of **Test Drive Unlimited 2** for Xbox 360 (Title ID `49470804`, Media ID `354638BE`).

---

## Highlights

- **Native Nintendo Switch (`deko3d` + ARM64) port** built on [renut_nx_ultimate_base](https://github.com/ChanseyIsTheBest/renut_nx_ultimate_base) and [ReXGlue](https://github.com/rexglue/rexglue-sdk).
- **Zero runtime shader compilation stutters:** all game shaders and predicted variants precompiled offline into the embedded DKSH cache (`0 uam compiles` during gameplay).
- **42%+ of guest CPU execution rewritten as native ARM64 / NEON:** including XDK LZX `LDI::DecodeAlignedBlock` / `DecodeVerbatimBlock`, Eden `edRender` command buffer dispatcher, `RenderStateCache::FlushDirtyShaderConstants`, `SphereInFrustum` / `Mat4x4`, MS-ADPCM / VMX audio mixers, and CRT bulk routines — compiled with real-hardware PGO + LTO (`SASRT_HOT_IN_PLACE`).
- **Internal TDU2 graphics & render-rate optimizations (no harsh pop-in):**
  - Staggered low-rate updates for secondary passes (`ENVMAP_*` / `SKYENVMAP` every 3 frames, `NOISE`/`OCEAN_NMAP` & `REFLECT 2D` every 2 frames; full-rate 100% shadows every frame with extended `0.88×` distance).
  - Frame-cap-aware dynamic world LOD (`g_edRender` `1.25–1.60`) and micro-object perspective screen-area culling (`tdu2_min_screen_size = 0.0065`, culling distant `<4.7 px` spheres beyond 25 m).
  - Tuned cubemap/shadow/grass/motion-vector budgets — all configurable via `tdu2.toml`.
- **Stutter & streaming fixes:** `HostPathFile::ReadSync` range-cache priority fix (caches 64 KB `bigfile1.big` zone rereads in 192 MB RAM), `kFastPipelines = 16384` (cuts pipeline cache conflicts 150×), and pre-allocated 256 MB `deko3d` image pool.
- **Unlocked 60 FPS support (1× normal physics):** switch seamlessly between `30 fps` and `60 fps` via `tdu2.toml` or live in-game (**`A + B + X + Y + L + R`** -> Framerate).
- **Nintendo Switch button layout** enabled by default, with full right-stick camera support and clean handheld/docked scaling.

---

## Performance Benchmarks (Nintendo Switch Mariko, Open-World Ibiza)

All measurements taken on real Nintendo Switch hardware (Mariko T210B01, 4-core Sphaira forwarder) driving through dense open-world Ibiza.
*Note: measurements below were recorded with full diagnostic telemetry enabled (`log_level = "info"`, `renut_gpu_profile`, `banjo_cpu_profiler`); disabling telemetry (the default in release `tdu2.toml`) yields an additional ~1–2 ms (~2–4 fps) of headroom.*

| Profile | Clocks (CPU / GPU / RAM) | Target | Resolution | Measured FPS (Ibiza) | 1% Low | Render Thread (Core 1) | GPU Time | Notes |
| --- | --- | --- | --- | --- | --- | --- | --- | --- |
| **Stock Handheld** | `1020 / 384 / 1331` MHz | 30 fps | 720p (DR 684–720p) | **25.3 – 28.6 fps** (~26.7 avg) | 15 – 18.6 fps | 26.2 – 35.1 ms | 26.7 – 29.3 ms | Playable at 100% stock clocks (~27.5–29.5 fps without logs) |
| **Recommended Handheld (30 fps)** | `1224 / 460.8 / 1600` MHz | 30 fps | Native 720p | **29.4 – 30.0 fps** (29.8 avg) | 18.9 – 22.0 fps | 22.5 – 30.7 ms | 22.6 – 24.6 ms | Locked 30 fps, ~9 ms GPU headroom, zero 100 ms hitches |
| **Overclock (60 fps unlock)** | `1963 / 768 / 2200` MHz | 60 fps | Native 720p | **50.3 – 59.6 fps** (~53 avg) | 31 – 44 fps | 13.5 – 19.1 ms | 14.1 – 16.1 ms | GPU already under 16.67 ms; ~53–60 fps without logs |
| **Locked 60 fps (Estimated OC)** | `~2295 / 844 / 2131+` MHz | 60 fps | Native 720p | **~60.0 fps** | ~45+ fps | <15 ms | <14 ms | Recommended OC target for locked 60 fps in dense city |

---

## Installation (Nintendo Switch)

1. Extract `TDU2-NX-1.0.0.zip` from [Releases](https://github.com/YottaImoto/TDU2-NX/releases) to the root of your Switch SD card, then copy your own extracted Xbox 360 game files into `game_root/` so the layout looks like:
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
       └── ... (extracted Xbox 360 game files)
   ```
2. **Launch via a 4-Core Forwarder (Required for best performance):**
   - Create a HOME screen forwarder in **Sphaira** pointing to `sdmc:/switch/tdu2-nx/tdu2-nx.nro`.
   - Enable **4-core mode** (gives the port all 4 CPU cores: Core 0 Main, Core 1 dedicated `renut render`, Core 2 Render/System, Core 3 Physics/Audio) and **Full RAM / Applet=Off**.

---

## Configuration (`tdu2.toml`)

All 281 optimized Switch defaults are compiled directly into `tdu2-nx.nro` (`app/katamari_switch_defaults.toml`), so `tdu2.toml` only needs user preferences:

```toml
# "30" (recommended for stock / 1224 MHz handheld) or "60" (overclocked Switch)
frame_cap = "30"

# 1 = English
user_language = 1

# false = Nintendo Switch A/B/X/Y labels, true = Xbox layout
input_xbox_layout = false
input_right_stick_throttle = false

# Show live FPS counter
banjo_show_fps = false
```

### In-Game Menu
Press **`A + B + X + Y + L + R`** at any time during gameplay to adjust `frame_cap` (`30` / `40` / `45` / `60` / `Off`), resolution, controls, and FPS overlay live.

### Internal TDU2 Graphics CVARs (Optional Overrides)
All defaults below are baked into v1.0.0 and can be overridden in `tdu2.toml` (`1.0` / `1` / `0.0` restores Xbox 360 stock):

| CVAR | v1.0.0 Default | Description |
| --- | --- | --- |
| `tdu2_render_lod_scale` / `tdu2_render_lod_max` | `1.25` / `1.60` | Base and dynamic upper world LOD multiplier (`g_edRender`) |
| `tdu2_min_screen_size` | `0.0065` | Perspective micro-object culling threshold beyond 25 m (`0.0` = off) |
| `tdu2_shadow_res_scale` / `tdu2_shadow_dist_scale` | `0.67` / `0.88` | Shadow map resolution (`512²`) and cascade distance (`84.5 m / 132 m`) |
| `tdu2_envmap_res_player` / `tdu2_envmap_res_opp` | `128` / `64` | Player and opponent reflection cubemap resolution |
| `tdu2_envmap_every` / `tdu2_ocean_every` / `tdu2_reflect_2d_every` | `3` / `2` / `2` | Staggered update cadence (frames) for cubemaps, ocean normals, and 2D reflections |
| `tdu2_reflect_layer2` | `0` | Disables secondary actor reflection layer |
| `tdu2_cubemap_vis_scale` / `tdu2_cubemap_min_size` | `0.25` / `60.0` | Reflection cubemap prop budget and minimum object size |
| `tdu2_massinstance_scale` / `tdu2_grass_scale` | `0.75` / `0.45` | Instanced prop and grass density multipliers |
| `tdu2_motion_vector` | `0` | Disables motion-vector buffer pass |

---

## Building from Source

Requires devkitPro (`devkitA64`, `libnx`, `deko3d`), CMake, Ninja, Python 3, and your own dumped Xbox 360 game executables (`default.xex`, `TestDrive2_DLL.xex`) for code generation and offline shader extraction.
See [docs/building.md](docs/building.md) for the full build, shader precompilation, and PGO training workflow.

---

## Credits

- **Eden Games and Atari** — creators of *Test Drive Unlimited 2* (2011). This is an unofficial, fan-made port with no affiliation.
- **YottaImoto** — TDU2-NX port.
- **ChanseyIsTheBest** — [renut_nx_ultimate_base](https://github.com/ChanseyIsTheBest/renut_nx_ultimate_base) and Switch optimization research.
- **masterspike52 & contributors** — [reNut](https://github.com/masterspike52/reNut) Direct3D-level renderer.
- **Tom Clay & Xenia team** — [ReXGlue SDK](https://github.com/rexglue/rexglue-sdk) and [Xenia](https://xenia.jp).
- **LoLrD** ([gtav-nx](https://github.com/LoLrD/gtav-nx)) and **KazekiKitten** ([fh1-nx](https://github.com/KazekiKitten/fh1-nx)) — Switch open-world render-rate, pacing, and screen-area culling inspiration.
- **StevensND** (`nfsmw-nx`), **nebadasSwifty** (`masseffect-nx`), **hedge-dev** (`XenosRecomp`), **renderbag** (`plume`), **fincs & devkitPro** (`deko3d`, `uam`, `devkitA64`, `libnx`), and **KhronosGroup** (`SPIRV-Cross`).

## Legal

Unofficial fan project with no affiliation to Eden Games, Atari, Microsoft, or Nintendo. *Test Drive Unlimited 2* is a trademark of its respective owners. You must provide your own legally obtained copy of the game; this repository contains no game files and no code generated from the game.
