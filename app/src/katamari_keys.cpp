// katamari-nx (2026-10-30): the keys of banjo-nx files this port does not build, because their code is written for
// N&B's addresses (cpu/banjo_reverb_native.cpp, cpu/banjo_xaudio_native.cpp, cpu/banjo_hot_guest.cpp,
// renut_engine/hooks.cpp, renut_engine/frameHooks.cpp). banjo-nx's enhancement table (cpu/banjo_enhancements.cpp) and
// Renut's renderer still read them by name, so they are defined here, off: nothing in this build uses their code.
// Each comes back with its own file once it has been moved to Beautiful Katamari's functions (docs/katamari-notes.md).

#include <rex/cvar.h>
#include <rex/logging.h>  // pgr3-nx (2026-12-01): renutSetPresentationInterval's line

#include <atomic>
#include <chrono>
#include <cstdint>
#include <cstdlib>
#include <string>
#include <thread>

#include "profiler/profiler.h"
#include "renut_engine/display_sync.h"
#include "renut_engine/frame_cap_grid.h"  // port 1761
#include "renut_engine/gpu/render/dynamic_budget.h"  // port 1766
#include "renut_engine/limiter_spin.h"  // port 698
#include "renut_engine/wake_boost.h"  // port 2045

// N&B's XAudio natives (its reverb and sample-rate converter at N&B's addresses).
// Port 698 (Street12-NX v0.91.0): see renut_engine/limiter_spin.h.
REXCVAR_DEFINE_BOOL(renut_limiter_spin_hint, false, "Nuts&Bolts/Performance",
                    "The frame limiter's last 50 us before a release spin on the CPU's yield hint, not 400 us of kernel yields "
                    "(65,000 syscalls a second at a 30 fps cap). false: as before. Read at start")
    .lifecycle(rex::cvar::Lifecycle::kInitOnly);
// Port 2045 (brazuca-nx, xsaja, 2026-12-28): renut_engine/wake_boost.h.
REXCVAR_DEFINE_INT32(renut_wake_priority, 0, "Nuts&Bolts/Performance",
                     "Switch: the priority of the thread that makes the frames while it waits (the frame limiter, the render thread, the display's next "
                     "image); its own comes back when the wait ends. For a game that fills cores 0 to 2: it is back on a core at once, not behind "
                     "the others' 10 ms turns. 57 (0x39) is ahead of the game's threads and behind the audio's. 0: not raised. Read at start")
    .range(0, 0x3B)
    .lifecycle(rex::cvar::Lifecycle::kInitOnly);
REXCVAR_DEFINE_BOOL(banjo_native_reverb, false, "Katamari/Not built", "N&B's native XAudio reverb (not in this port)")
    .lifecycle(rex::cvar::Lifecycle::kInitOnly);
REXCVAR_DEFINE_BOOL(banjo_native_reverb_verify, false, "Katamari/Not built", "Verify mode of the above (not in this port)")
    .lifecycle(rex::cvar::Lifecycle::kInitOnly);
REXCVAR_DEFINE_BOOL(banjo_native_xaudio_src, false, "Katamari/Not built", "N&B's native XAudio SRC (not in this port)")
    .lifecycle(rex::cvar::Lifecycle::kInitOnly);
REXCVAR_DEFINE_BOOL(banjo_native_xaudio_src_verify, false, "Katamari/Not built", "Verify mode of the above (not in this port)")
    .lifecycle(rex::cvar::Lifecycle::kInitOnly);

// The hand-written natives' keys and banjo_hot_count are cpu/banjo_hot_guest.cpp's (Katamari's natives: memset and the
// matrix routines, cpu/hot/banjo_hand_natives.h).

// renut_engine/hooks.cpp's MSAA switch: N&B's own key, read only by its mid-asm hooks at N&B's render-target setup
// (hooks.cpp, which this port does not build). Renut's renderer reads msaa_level (1/2/4) instead (vivapinata-nx's note,
// 2026-11-12; docs/katamari-notes.md, run emu3_nomsaa). Kept so the tomls that name it still load.
REXCVAR_DEFINE_BOOL(disable_msaa, false, "Katamari/Graphics",
                    "Not read in this port (N&B's key): msaa_level sets the samples (4, 2 or 1)");

// The frame cap (renut_engine/frameHooks.cpp's limiter, not built here because of its N&B hooks).
// pgr3-nx (2026-12-01, the city runs against the emulated GPU): "Game", the default here, paces as the game's own
// presentation interval asks (D3DPRESENT_PARAMETERS.PresentationInterval at CreateDevice, d3d/hooks/device.cpp:
// renutSetPresentationInterval): PGR3 asks for D3DPRESENT_INTERVAL_TWO, 30 fps on the 360, and Renut ignored it, so the
// game ran at the display's refresh or faster (72-98 game frames a second in a PC race) and its speed motion blur,
// which follows the camera's movement in a frame, was a half to a third of the console's (Tokyo at 101 mph: none
// visible; the emulated GPU's reference blurred). Interval 1 or immediate (Geometry Wars, Katamari): as "Off".
REXCVAR_DEFINE_STRING(frame_cap, "Game", "Katamari/Performance",
                      "Frame rate cap: Game (the default: the game's own presentation interval, PGR3's 30 fps as on "
                      "the Xbox 360), Off (no cap: up to the display's refresh; smoother, PGR3's motion blur weaker) or "
                      "a number of frames a second")
    .lifecycle(rex::cvar::Lifecycle::kInitOnly);

// Port 1761 (svr2007-nx, seaman-271, 2026-12-27): a game that presents at every refresh and moves a 60th of a second each frame ran four
// times too fast on a 240 Hz display: the 360's refresh is 60 Hz. The Switch's display is a 60 Hz one: nothing is paced there.
REXCVAR_DEFINE_BOOL(frame_cap_game_one_refresh, true, "Katamari/Performance",
                    "PC builds, with frame_cap Game: a game that presents at every refresh is paced at 60 frames a second, the Xbox 360's "
                    "refresh, whatever the display's is. false: as fast as the display goes, as before")
    .lifecycle(rex::cvar::Lifecycle::kInitOnly);

// pgr3-nx (2026-12-01): the game's presentation interval (D3DPRESENT_INTERVAL_*: 1 one refresh, 2 two, 4 three, 8 four,
// 0x80000000 immediate), set at its CreateDevice; frame_cap "Game" paces 60 / refreshes a second (0: no cap).
static std::atomic<int> g_game_interval_fps{0};
void renutSetPresentationInterval(uint32_t interval) {
  renut::dynamic_budget::g_present_interval.store(interval, std::memory_order_relaxed);  // port 1766
#if defined(__SWITCH__)
  constexpr bool one_refresh = false;  // (its display paces it)
#else
  const bool one_refresh = REXCVAR_GET(frame_cap_game_one_refresh);  // port 1761
#endif
  const int fps = banjo::display_sync::IntervalFps(interval, one_refresh);
  // Port 496 (hardened): the first call is always logged (a game asking for one refresh or immediate says so too).
  static std::atomic<bool> logged{false};
  if (g_game_interval_fps.exchange(fps, std::memory_order_relaxed) != fps || fps ||
      !logged.exchange(true, std::memory_order_relaxed))
    REXLOG_INFO("[renut] the game's presentation interval {:08X}: frame_cap \"Game\" paces {}", interval,
                fps ? std::to_string(fps) + " frames a second" : std::string("as \"Off\" (the display's refresh)"));
}
namespace {
// frame_cap's value as frames a second; -1 for "Game" (the game's interval, read at each frame).
int FrameCapSetting() {
  const std::string &v = REXCVAR_GET(frame_cap);
  if (v == "Game" || v == "game")
    return -1;
  // Port 1888: "30", "60": without the C library's strtol, once a frame (as port 1699's SmallNumber).
  if (v.size() == 2) {
    const uint32_t a = uint8_t(v[0]) - '0', b = uint8_t(v[1]) - '0';
    if (a < 10 && b < 10)
      return int(a * 10 + b);
  }
  return v.empty() || v == "Off" ? 0 : std::atoi(v.c_str());
}
}  // namespace

// katamari-nx (2026-11-02, the user's request: a 30 fps cap in katamari.toml, off by default): renutFrameLimit of
// renut_engine/frameHooks.cpp, called at the end of the game's Swap (d3d/hooks/device.cpp). With the display's refresh
// known (the Switch) a frame is released at a refresh plus the measured phase (renut_engine/display_sync.h), else on its
// own timer; a late frame goes at once. Off, it returns at the first test and starts no thread.
// blur-nx (2026-11-18, the game menu): the cap chosen in the menu, from the next frame (-1: frame_cap's, read at start).
// The key itself stays as read (a string another thread would be writing); the menu writes the player's file.
static std::atomic<int> g_frame_cap_live{-1};
// pgr3-nx (2026-12-01): -2 is "Game" (the game's presentation interval).
void BlurSetFrameCapLive(int fps) {
  g_frame_cap_live.store(fps == -2 ? -2 : fps < 0 ? 0 : fps, std::memory_order_relaxed);
}
int BlurFrameCapNow() {
  const int live = g_frame_cap_live.load(std::memory_order_relaxed);
  if (live >= 0)
    return live;
  const int setting = live == -2 ? -1 : FrameCapSetting();
  return setting < 0 ? g_game_interval_fps.load(std::memory_order_relaxed) : setting;
}

// Port 742 (blacklight_reswitch; renut_lsfg_low_latency): the rate LSFG holds the game to (30, 25 or 20; 0: none), from
// lsfg_present.cpp at each frame it shows. A port with a limiter of its own takes this and the line that reads it.
std::atomic<int> g_renut_lsfg_hold_fps{0};

// Port 1699 (host code round, 2026-12-27): what the limiter knows from one frame to the next, on one line and made at the first frame. They were
// seven statics, each with a guard asked every frame, and the frame's length was divided and rounded anew. The last look at the clock is the
// one that ended the wait; a frame that did not wait notes no wait (that took a lock).
struct alignas(64) LimiterKeeps {
  std::chrono::steady_clock::time_point next{};
  std::chrono::steady_clock::duration frame{};  // 1 / fps
  uint64_t previous_release = 0;
  int fps = 0;
  int configured = 0;
  bool made = false, started = false, pacing = false, drain = false, spin_hint = false;
};
static constinit LimiterKeeps g_limiter;
[[gnu::cold, gnu::noinline]] static void MakeLimiter(LimiterKeeps &k) {
  k.configured = FrameCapSetting();
  k.pacing = banjo::display_sync::FramePacingOn();
  k.drain = banjo::display_sync::QueueDrainOn();
  k.spin_hint = renut::limiter::SpinHintOn();  // port 698
  k.made = true;
}

void renutFrameLimit() {
  using clock = std::chrono::steady_clock;
  LimiterKeeps &k = g_limiter;  // (the game's Swap thread alone)
  if (!k.made) [[unlikely]]
    MakeLimiter(k);
  const int live = g_frame_cap_live.load(std::memory_order_relaxed);
  int fps = live >= 0 ? live
            : (live == -2 || k.configured < 0) ? g_game_interval_fps.load(std::memory_order_relaxed)  // "Game"
                                               : k.configured;
  // Port 742: LSFG's 25 x2 / 20 x2, the game at that rate at most (a lower cap stays).
  if (const int held = g_renut_lsfg_hold_fps.load(std::memory_order_relaxed); held > 0 && (fps <= 0 || fps > held))
    fps = held;
  // pacman-nx (2026-11-03, pacman_vblank_display_sync, futari-nx's): with no frame cap the display's refresh starts the
  // game's next frame (display_sync.h). The game's speed follows its frames.
  if (fps <= 0) {
    if (k.pacing)
      banjo::display_sync::WaitForFrameStart();
    return;
  }
  // sa2-nx (2026-10-28, sa2_renut_queue_drain): this release a refresh later, once, when the display thread asks.
  const bool hold = k.drain && banjo::display_sync::TakeHold();
  constexpr uint64_t kRefreshNs = 16'666'667ull;
  const clock::time_point wait_start = clock::now();
  clock::time_point now = wait_start;
  if (!k.started) [[unlikely]] {
    banjo::display_sync::Start();
    k.next = now;
    k.started = true;
  }
  if (fps != k.fps) [[unlikely]] {
    k.frame = std::chrono::duration_cast<clock::duration>(std::chrono::duration<double>(1.0 / fps));
    k.fps = fps;
  }
  const auto frame = k.frame;
  const bool spin_hint = k.spin_hint;
  const auto wait_until = [&](clock::time_point target) {
    now = clock::now();
    if (now >= target)
      return;
    const renut::WakeBoost boost;  // port 2045
    const auto kTail = boost.Tail(renut::limiter::Tail(spin_hint));
    for (;;) {
      now = clock::now();
      if (now >= target)
        break;
      if (target - now > kTail)
        std::this_thread::sleep_for(target - now - kTail);
      else
        renut::limiter::SpinPause(spin_hint);
    }
  };
  bool anchored = false;
  uint64_t release = banjo::display_sync::NextRelease(
      uint64_t(std::chrono::duration_cast<std::chrono::nanoseconds>(now.time_since_epoch()).count()), k.previous_release,
      uint64_t(std::chrono::duration_cast<std::chrono::nanoseconds>(frame).count()), &anchored);
  if (release && hold)
    release += kRefreshNs;
  if (release) {
    k.previous_release = release;
    k.next = clock::time_point(std::chrono::duration_cast<clock::duration>(std::chrono::nanoseconds(release)));
    wait_until(k.next);
    banjo::display_sync::NoteRelease(release, anchored);
  } else {
    k.previous_release = 0;
    k.next += frame;
    if (k.next <= now)
      k.next = now;  // a slow frame: from the present, no burst to catch up
    else
      wait_until(k.next);
  }
  banjo::profiler::RecordLimiterWait(std::chrono::duration<double, std::milli>(now - wait_start).count());
}

// banjo-nx's PM4 renderer's D3D-level fast paths (me/banjo_d3d_clear.h, me/banjo_d3d_native.h, defined there because
// banjo_me_hooks.cpp includes them): its hooks are N&B's, so off here (masseffect_renderer_native stays false anyway).
REXCVAR_DEFINE_BOOL(banjo_d3d_api_clear, false, "Katamari/Not built", "banjo-nx's PM4 renderer: Clear markers (not in this port)")
    .lifecycle(rex::cvar::Lifecycle::kInitOnly);
REXCVAR_DEFINE_BOOL(banjo_d3d_api_resolve, false, "Katamari/Not built", "banjo-nx's PM4 renderer: Resolve markers (not in this port)")
    .lifecycle(rex::cvar::Lifecycle::kInitOnly);
REXCVAR_DEFINE_BOOL(banjo_d3d_native_draw_indexed, false, "Katamari/Not built", "banjo-nx's PM4 renderer: native DrawIndexed (not in this port)")
    .lifecycle(rex::cvar::Lifecycle::kInitOnly);
REXCVAR_DEFINE_BOOL(banjo_d3d_native_draw_vertices, false, "Katamari/Not built", "banjo-nx's PM4 renderer: native DrawVertices (not in this port)")
    .lifecycle(rex::cvar::Lifecycle::kInitOnly);

// Game frames presented (banjo-nx counted them in banjo_me_hooks.cpp's Swap hook): Renut's Present hook counts them
// here (d3d/hooks/draw.cpp); the captures' video waits on it.
std::atomic<uint64_t> g_banjo_game_frames{0};


// g_banjo_store_cards (whether the generated code marks the store cards) is cpu/banjo_hot_guest.cpp's again.

// renut_engine/cvar_menu.cpp's toml writer (N&B's in-game settings menu, not built): the keyboard controls dialog
// calls it after a rebind. Not written here: the toml a test or the user wrote stays as it is.
void RenutSaveConfig() {}

// tdu2-nx: Internal TDU2 graphics/LOD/shadow/cubemap/grass tuning CVARs.
// Read once on boot by tdu2_gfx_tweaks.h hooks inside TestDrive2_DLL (defaults = 100% Xbox 360 stock).
REXCVAR_DEFINE_BOOL(tdu2_gfx_log, false, "TDU2/Graphics",
                    "Log intercepted TDU2 internal graphics INI settings and live .data globals at boot")
    .lifecycle(rex::cvar::Lifecycle::kInitOnly);
REXCVAR_DEFINE_DOUBLE(tdu2_lod_scale, 1.0, "TDU2/Graphics",
                      "Multiplier for TDU2 SET_GLOBAL_LOD_FACTOR (1.0 = Xbox 360 stock)")
    .lifecycle(rex::cvar::Lifecycle::kInitOnly);
REXCVAR_DEFINE_DOUBLE(tdu2_map_lod_scale, 1.0, "TDU2/Graphics",
                      "Multiplier for TDU2 MAP_LOD_SELECTION_SCALE (1.0 = Xbox 360 stock)")
    .lifecycle(rex::cvar::Lifecycle::kInitOnly);
REXCVAR_DEFINE_DOUBLE(tdu2_map_always_vis_radius, -1.0, "TDU2/Graphics",
                      "Override for TDU2 MAP_LOD_ALWAYS_VISIBLE_RADIUS (-1 = Xbox 360 stock)")
    .lifecycle(rex::cvar::Lifecycle::kInitOnly);
REXCVAR_DEFINE_DOUBLE(tdu2_massinstance_scale, 1.0, "TDU2/Graphics",
                      "Multiplier for TDU2 MASSINSTANCE_VIS_MAX instanced prop budget (1.0 = stock)")
    .lifecycle(rex::cvar::Lifecycle::kInitOnly);
REXCVAR_DEFINE_DOUBLE(tdu2_cubemap_vis_scale, 1.0, "TDU2/Graphics",
                      "Multiplier for TDU2 MASSINSTANCE_VIS_MAX_CUBEMAP reflection prop budget (1.0 = stock)")
    .lifecycle(rex::cvar::Lifecycle::kInitOnly);
REXCVAR_DEFINE_DOUBLE(tdu2_cubemap_min_size, -1.0, "TDU2/Graphics",
                      "Override for TDU2 MASSINSTANCE_VIS_CUBEMAP_MIN_SIZE (-1 = stock 25.0; higher skips small props in reflections)")
    .lifecycle(rex::cvar::Lifecycle::kInitOnly);
REXCVAR_DEFINE_DOUBLE(tdu2_grass_scale, 1.0, "TDU2/Graphics",
                      "Multiplier for TDU2 grass billboard & belt counts (1.0 = stock)")
    .lifecycle(rex::cvar::Lifecycle::kInitOnly);
REXCVAR_DEFINE_INT32(tdu2_grass_enabled, -1, "TDU2/Graphics",
                     "Override TDU2 GRASSENABLED (-1 = stock, 0 = off, 1 = on)")
    .lifecycle(rex::cvar::Lifecycle::kInitOnly);
REXCVAR_DEFINE_DOUBLE(tdu2_car_lod_scale, 1.0, "TDU2/Graphics",
                      "Multiplier for TDU2 CAR_LOD_SCALE (1.0 = stock)")
    .lifecycle(rex::cvar::Lifecycle::kInitOnly);
REXCVAR_DEFINE_INT32(tdu2_envmap_res_player, 0, "TDU2/Graphics",
                     "Override TDU2 player reflection cubemap resolution (0 = stock 256; e.g. 128)")
    .lifecycle(rex::cvar::Lifecycle::kInitOnly);
REXCVAR_DEFINE_INT32(tdu2_envmap_res_opp, 0, "TDU2/Graphics",
                     "Override TDU2 opponent reflection cubemap resolution (0 = stock 128; e.g. 64)")
    .lifecycle(rex::cvar::Lifecycle::kInitOnly);
REXCVAR_DEFINE_DOUBLE(tdu2_shadow_res_scale, 1.0, "TDU2/Graphics",
                      "Scale for TDU2 SET_SHADOWS_RESOLUTION cascades (1.0 = stock, rounded to 64px)")
    .lifecycle(rex::cvar::Lifecycle::kInitOnly);
REXCVAR_DEFINE_DOUBLE(tdu2_shadow_dist_scale, 1.0, "TDU2/Graphics",
                      "Scale for TDU2 shadow max cast distance & cascade slices (1.0 = stock)")
    .lifecycle(rex::cvar::Lifecycle::kInitOnly);
REXCVAR_DEFINE_DOUBLE(tdu2_z_far_scale, 1.0, "TDU2/Graphics",
                      "Scale for TDU2 SET_Z_FAR camera far clip distance (1.0 = stock)")
    .lifecycle(rex::cvar::Lifecycle::kInitOnly);
REXCVAR_DEFINE_INT32(tdu2_motion_vector, -1, "TDU2/Graphics",
                     "Override TDU2 ENABLEMOTIONVECTOR (-1 = stock, 0 = off, 1 = on)")
    .lifecycle(rex::cvar::Lifecycle::kInitOnly);
REXCVAR_DEFINE_INT32(tdu2_traffic_max, -1, "TDU2/Graphics",
                     "Override TDU2 TRAFFICMAXCOUNT (-1 = stock, 0..12)")
    .lifecycle(rex::cvar::Lifecycle::kInitOnly);
REXCVAR_DEFINE_DOUBLE(tdu2_render_lod_scale, 1.0, "TDU2/Graphics",
                      "Base world render LOD scale written to g_edRender+292/+296 via sub_88F13930 (1.0 = Xbox 360 stock, >1.0 = closer LOD/cull across all 10 world/foliage/prop subsystems)")
    .lifecycle(rex::cvar::Lifecycle::kHotReload);
REXCVAR_DEFINE_DOUBLE(tdu2_render_lod_max, 0.0, "TDU2/Graphics",
                      "Optional dynamic upper bound for g_edRender+292/+296 LOD scale (0 = static tdu2_render_lod_scale; >tdu2_render_lod_scale = auto-ramps when frame time exceeds target to hold 30 fps)")
    .lifecycle(rex::cvar::Lifecycle::kInitOnly);
REXCVAR_DEFINE_INT32(tdu2_shadow_med_every, 1, "TDU2/Graphics",
                     "Update RT SHADOW MEDIUM every N frames (1 = stock every frame, 2 = 15 Hz, 0 = off)")
    .lifecycle(rex::cvar::Lifecycle::kHotReload);
REXCVAR_DEFINE_INT32(tdu2_shadow_far_every, 1, "TDU2/Graphics",
                     "Update RT SHADOW FAR every N frames (1 = stock every frame, 2..4 = staggered low rate, 0 = off)")
    .lifecycle(rex::cvar::Lifecycle::kHotReload);
REXCVAR_DEFINE_INT32(tdu2_envmap_every, 1, "TDU2/Graphics",
                     "Update ENVMAP_* and SKYENVMAP passes every N frames (1 = stock, 2..4 = staggered low rate, 0 = off)")
    .lifecycle(rex::cvar::Lifecycle::kHotReload);
REXCVAR_DEFINE_INT32(tdu2_ocean_every, 1, "TDU2/Graphics",
                     "Update NOISE_COMP/NOISE_ASS/OCEAN_NMAP passes every N frames (1 = stock, 2..4 = low rate, 0 = off)")
    .lifecycle(rex::cvar::Lifecycle::kHotReload);
REXCVAR_DEFINE_INT32(tdu2_reflect_2d_every, 1, "TDU2/Graphics",
                     "Update REFLECT 2D and REFLECT FOR ACTORS 1ST LAYER every N frames (1 = stock, 2..4 = low rate, 0 = off)")
    .lifecycle(rex::cvar::Lifecycle::kHotReload);
REXCVAR_DEFINE_INT32(tdu2_reflect_layer2, -1, "TDU2/Graphics",
                     "Override REFLECT FOR ACTORS 2ND LAYER pass (-1 = stock, 0 = off, 1 = on)")
    .lifecycle(rex::cvar::Lifecycle::kInitOnly);
REXCVAR_DEFINE_INT32(tdu2_zprepass_enabled, -1, "TDU2/Graphics",
                     "Override ZPREPASS/ZPREPASS_CAR/ZPREPASS_CAR_OPPOSANT passes (-1 = stock, 0 = off, 1 = on)")
    .lifecycle(rex::cvar::Lifecycle::kInitOnly);
REXCVAR_DEFINE_BOOL(tdu2_pass_log, false, "TDU2/Graphics",
                    "Log active TDU2 render passes and draw-list item counts during gameplay")
    .lifecycle(rex::cvar::Lifecycle::kInitOnly);
REXCVAR_DEFINE_DOUBLE(tdu2_min_screen_size, 0.0, "TDU2/Graphics",
                      "Minimum projected screen-height ratio for distant (>25m) perspective spheres in SphereInFrustum (0.0 = stock off, 0.0065 culls <4.7px objects at 720p)")
    .lifecycle(rex::cvar::Lifecycle::kInitOnly);

struct Tdu2GfxTweaks {
  bool log;
  float lod_scale;
  float map_lod_scale;
  float map_always_vis_radius;
  float massinstance_scale;
  float cubemap_vis_scale;
  float cubemap_min_size;
  float grass_scale;
  int32_t grass_enabled;
  float car_lod_scale;
  int32_t envmap_res_player;
  int32_t envmap_res_opp;
  float shadow_res_scale;
  float shadow_dist_scale;
  float z_far_scale;
  int32_t motion_vector;
  int32_t traffic_max;
  float render_lod_scale;
  float render_lod_max;
  int32_t shadow_med_every;
  int32_t shadow_far_every;
  int32_t envmap_every;
  int32_t ocean_every;
  int32_t reflect_2d_every;
  int32_t reflect_layer2;
  int32_t zprepass_enabled;
  bool pass_log;
  float min_screen_size;
  float zoom_reach_x, zoom_reach_y;
};

#if defined(_WIN32)
#define TDU2_GFX_EXPORT __declspec(dllexport)
#else
#define TDU2_GFX_EXPORT
#endif

static Tdu2GfxTweaks& Tdu2MutableGfxTweaks() {
  static Tdu2GfxTweaks tweaks = []() {
    Tdu2GfxTweaks t{};
    t.log                   = REXCVAR_GET(tdu2_gfx_log);
    t.lod_scale             = float(REXCVAR_GET(tdu2_lod_scale));
    t.map_lod_scale         = float(REXCVAR_GET(tdu2_map_lod_scale));
    t.map_always_vis_radius = float(REXCVAR_GET(tdu2_map_always_vis_radius));
    t.massinstance_scale    = float(REXCVAR_GET(tdu2_massinstance_scale));
    t.cubemap_vis_scale     = float(REXCVAR_GET(tdu2_cubemap_vis_scale));
    t.cubemap_min_size      = float(REXCVAR_GET(tdu2_cubemap_min_size));
    t.grass_scale           = float(REXCVAR_GET(tdu2_grass_scale));
    t.grass_enabled         = REXCVAR_GET(tdu2_grass_enabled);
    t.car_lod_scale         = float(REXCVAR_GET(tdu2_car_lod_scale));
    t.envmap_res_player     = REXCVAR_GET(tdu2_envmap_res_player);
    t.envmap_res_opp        = REXCVAR_GET(tdu2_envmap_res_opp);
    t.shadow_res_scale      = float(REXCVAR_GET(tdu2_shadow_res_scale));
    t.shadow_dist_scale     = float(REXCVAR_GET(tdu2_shadow_dist_scale));
    t.z_far_scale           = float(REXCVAR_GET(tdu2_z_far_scale));
    t.motion_vector         = REXCVAR_GET(tdu2_motion_vector);
    t.traffic_max           = REXCVAR_GET(tdu2_traffic_max);
    t.render_lod_scale      = float(REXCVAR_GET(tdu2_render_lod_scale));
    t.render_lod_max        = float(REXCVAR_GET(tdu2_render_lod_max));
    t.shadow_med_every      = REXCVAR_GET(tdu2_shadow_med_every);
    t.shadow_far_every      = REXCVAR_GET(tdu2_shadow_far_every);
    t.envmap_every          = REXCVAR_GET(tdu2_envmap_every);
    t.ocean_every           = REXCVAR_GET(tdu2_ocean_every);
    t.reflect_2d_every      = REXCVAR_GET(tdu2_reflect_2d_every);
    t.reflect_layer2        = REXCVAR_GET(tdu2_reflect_layer2);
    t.zprepass_enabled      = REXCVAR_GET(tdu2_zprepass_enabled);
    t.pass_log              = REXCVAR_GET(tdu2_pass_log);
    t.min_screen_size       = float(REXCVAR_GET(tdu2_min_screen_size));
    t.zoom_reach_x = t.zoom_reach_y = 1.0f;
    return t;
  }();
  return tweaks;
}

extern "C" TDU2_GFX_EXPORT const Tdu2GfxTweaks* Tdu2_GetGfxTweaks() { return &Tdu2MutableGfxTweaks(); }

// The settings the hooks read at each frame, as the game menu set them (render/surfaces.cpp, once a frame).
extern "C" void Tdu2_RefreshGfxTweaks() {
  Tdu2GfxTweaks& t = Tdu2MutableGfxTweaks();
  t.render_lod_scale = float(REXCVAR_GET(tdu2_render_lod_scale));
  t.shadow_med_every = REXCVAR_GET(tdu2_shadow_med_every);
  t.shadow_far_every = REXCVAR_GET(tdu2_shadow_far_every);
  t.envmap_every = REXCVAR_GET(tdu2_envmap_every);
  t.ocean_every = REXCVAR_GET(tdu2_ocean_every);
  t.reflect_2d_every = REXCVAR_GET(tdu2_reflect_2d_every);
}

// The part of the frame the zoom shows (screen_zoom.h VisibleReach; render/surfaces.cpp, once a frame). 1: all of it.
extern "C" void Tdu2_SetZoomReach(float x, float y) {
  Tdu2GfxTweaks& t = Tdu2MutableGfxTweaks();
  t.zoom_reach_x = x;
  t.zoom_reach_y = y;
}

extern "C" TDU2_GFX_EXPORT int32_t Tdu2_GetFrameCapFps() {
  return BlurFrameCapNow();
}

extern "C" TDU2_GFX_EXPORT void Tdu2_LogGfx(const char* msg) {
  if (msg) REXLOG_INFO("[tdu2-gfx] {}", msg);
}
