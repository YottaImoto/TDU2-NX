// tdu2-nx: Internal TDU2 graphics/LOD/shadow/cubemap/grass hooks.
// Intercepts TDU2's native INI command setters, GraphicsSettings::Apply (sub_88C575A8),
// and RenderPipeline init (sub_88F484C0) to log original Xbox 360 values and apply
// user-configurable scaling from tdu2.toml.
// All hooks run ONLY at boot / settings apply (zero per-frame overhead, zero PGO impact).
// Every hook mutates arguments/globals in-place and returns false so the original
// recompiled TDU2 function executes normally and updates all internal side effects.
#pragma once

#include <atomic>
#include <chrono>
#include <cmath>
#include <cstdint>
#include <cstdio>
#include <cstring>

#if defined(_WIN32)
#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>
#endif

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
  float zoom_reach_x, zoom_reach_y;  // the part of the frame the screen zoom shows; 1 = all of it
};

DECLARE_REX_FUNC(sub_889EE430);
DECLARE_REX_FUNC(sub_889EE4F0);

#if !defined(_WIN32)
extern "C" const Tdu2GfxTweaks* Tdu2_GetGfxTweaks();
extern "C" void Tdu2_LogGfx(const char* msg);
extern "C" int32_t Tdu2_GetFrameCapFps();
#endif

namespace tdu2::natives {

namespace gfx {

inline const Tdu2GfxTweaks* GetTweaks() {
#if defined(_WIN32)
  static const Tdu2GfxTweaks* cached = []() -> const Tdu2GfxTweaks* {
    HMODULE exe = GetModuleHandleW(nullptr);
    if (!exe) return nullptr;
    using Fn = const Tdu2GfxTweaks* (*)();
    auto fn = reinterpret_cast<Fn>(GetProcAddress(exe, "Tdu2_GetGfxTweaks"));
    return fn ? fn() : nullptr;
  }();
  return cached;
#else
  return Tdu2_GetGfxTweaks();
#endif
}

inline void Log(const char* msg) {
#if defined(_WIN32)
  static auto fn = []() {
    HMODULE exe = GetModuleHandleW(nullptr);
    using Fn = void (*)(const char*);
    return exe ? reinterpret_cast<Fn>(GetProcAddress(exe, "Tdu2_LogGfx")) : nullptr;
  }();
  if (fn) fn(msg);
#else
  Tdu2_LogGfx(msg);
#endif
}

inline float GetTargetFrameMs() {
#if defined(_WIN32)
  static auto fn = []() {
    HMODULE exe = GetModuleHandleW(nullptr);
    using Fn = int32_t (*)();
    return exe ? reinterpret_cast<Fn>(GetProcAddress(exe, "Tdu2_GetFrameCapFps")) : nullptr;
  }();
  const int32_t fps = fn ? fn() : 30;
#else
  const int32_t fps = Tdu2_GetFrameCapFps();
#endif
  if (fps >= 40 && fps <= 120) return 1000.0f / float(fps);
  if (fps == 0) return 16.667f;  // "Off" (unlocked 60 Hz display)
  return 33.333f;
}

[[gnu::always_inline]] inline float GetMinScreenSize() {
  static const float cached = []() -> float {
    const auto* t = GetTweaks();
    return (t && t->min_screen_size > 0.0f) ? t->min_screen_size : 0.0f;
  }();
  return cached;
}

inline float LdF32(uint8_t* base, uint32_t ea) {
  uint32_t u = detail::Ld32(detail::Raw(base, ea));
  float f;
  std::memcpy(&f, &u, 4);
  return f;
}

inline void StF32(uint8_t* base, uint32_t ea, float f) {
  uint32_t u;
  std::memcpy(&u, &f, 4);
  detail::St32(detail::Raw(base, ea), u);
  detail::CardRange(base, ea, 4u);
}

inline uint32_t LdU32(uint8_t* base, uint32_t ea) {
  return detail::Ld32(detail::Raw(base, ea));
}

inline void StU32(uint8_t* base, uint32_t ea, uint32_t v) {
  detail::St32(detail::Raw(base, ea), v);
  detail::CardRange(base, ea, 4u);
}

inline uint16_t LdU16(uint8_t* base, uint32_t ea) {
  uint16_t v;
  std::memcpy(&v, detail::Raw(base, ea), 2);
  return __builtin_bswap16(v);
}

inline void StU16(uint8_t* base, uint32_t ea, uint16_t v) {
  uint16_t be = __builtin_bswap16(v);
  std::memcpy(detail::Raw(base, ea), &be, 2);
  detail::CardRange(base, ea, 2u);
}

inline uint8_t LdU8(uint8_t* base, uint32_t ea) {
  return *detail::Raw(base, ea);
}

inline void StU8(uint8_t* base, uint32_t ea, uint8_t v) {
  *detail::Raw(base, ea) = v;
  detail::CardRange(base, ea, 1u);
}

inline uint32_t ScaleShadowRes(uint32_t orig, float scale) {
  if (orig == 0u || std::fabs(scale - 1.0f) < 1e-4f) return orig;
  float v = float(orig) * scale;
  uint32_t r = uint32_t(std::lround(v / 64.0f)) * 64u;
  if (r < 128u) r = 128u;
  if (r > 2048u) r = 2048u;
  return r;
}

inline uint32_t ScaleU32(uint32_t orig, float scale, uint32_t min_v) {
  if (std::fabs(scale - 1.0f) < 1e-4f) return orig;
  if (orig == 0u) return 0u;
  int64_t v = int64_t(std::llround(double(orig) * double(scale)));
  if (v < int64_t(min_v)) v = int64_t(min_v);
  return uint32_t(v);
}

inline void CopyGuestCStr(uint8_t* base, uint32_t ea, char* out, size_t cap) {
  if (!cap) return;
  size_t i = 0;
  for (; i + 1 < cap; ++i) {
    char c = char(*detail::Raw(base, ea + uint32_t(i)));
    if (c == '\0') break;
    out[i] = (c >= 32 && c < 127) ? c : '?';
  }
  out[i] = '\0';
}

// Bitmask tracking which settings were already intercepted by INI setters so
// GraphicsSettings::Apply (sub_88C575A8) and RenderPipeline init (sub_88F484C0)
// never double-scale a setting that an INI command already scaled.
enum SeenBit : uint32_t {
  kLodFactor     = 1u << 0,
  kMapLodScale   = 1u << 1,
  kMapAlwaysVis  = 1u << 2,
  kMassInstMax   = 1u << 3,
  kMassInstCube  = 1u << 4,
  kGrassPerEdge  = 1u << 5,
  kBeltUltraNear = 1u << 6,
  kBeltNear      = 1u << 7,
  kBeltFar       = 1u << 8,
  kEnvMapRes     = 1u << 9,
  kShadowRes     = 1u << 10,
  kCarLodScale   = 1u << 11,
  kMotionVec     = 1u << 12,
  kZFar          = 1u << 13,
};

inline std::atomic<uint32_t> g_seen_mask{0u};
inline std::atomic<uint32_t> g_render_pipeline_ea{0u};
inline std::atomic<bool> g_apply_done{false};
inline std::atomic<bool> g_pipe_done{false};

}  // namespace gfx

// 1. SET_GLOBAL_LOD_FACTOR (sub_88F3DE40): float at r4+232 -> 0x89065A5C & g_Gfx+596
inline bool n_88F3DE40(PPCContext& ctx, uint8_t* base) {
  const auto* t = gfx::GetTweaks();
  if (!t) return false;
  uint32_t ea = ctx.r4.u32 + 232u;
  float orig = gfx::LdF32(base, ea);
  float nv = orig * t->lod_scale;
  if (std::fabs(t->lod_scale - 1.0f) >= 1e-4f) gfx::StF32(base, ea, nv);
  gfx::g_seen_mask.fetch_or(gfx::kLodFactor, std::memory_order_relaxed);
  if (t->log) {
    char buf[128];
    std::snprintf(buf, sizeof(buf), "SET_GLOBAL_LOD_FACTOR: %.4f -> %.4f", orig, nv);
    gfx::Log(buf);
  }
  return false;
}

// 2. MAP_LOD_SELECTION_SCALE (sub_88F3C3E8): float at r4+232 -> 0x89062248 & g_Gfx+604
inline bool n_88F3C3E8(PPCContext& ctx, uint8_t* base) {
  const auto* t = gfx::GetTweaks();
  if (!t) return false;
  uint32_t ea = ctx.r4.u32 + 232u;
  float orig = gfx::LdF32(base, ea);
  float nv = orig * t->map_lod_scale;
  if (std::fabs(t->map_lod_scale - 1.0f) >= 1e-4f) gfx::StF32(base, ea, nv);
  gfx::g_seen_mask.fetch_or(gfx::kMapLodScale, std::memory_order_relaxed);
  if (t->log) {
    char buf[128];
    std::snprintf(buf, sizeof(buf), "MAP_LOD_SELECTION_SCALE: %.4f -> %.4f", orig, nv);
    gfx::Log(buf);
  }
  return false;
}

// 3. MAP_LOD_ALWAYS_VISIBLE_RADIUS (sub_88F3C3C8): float at r4+232 -> 0x8906224C & g_Gfx+608
inline bool n_88F3C3C8(PPCContext& ctx, uint8_t* base) {
  const auto* t = gfx::GetTweaks();
  if (!t) return false;
  uint32_t ea = ctx.r4.u32 + 232u;
  float orig = gfx::LdF32(base, ea);
  float nv = (t->map_always_vis_radius >= 0.0f) ? t->map_always_vis_radius : orig;
  if (t->map_always_vis_radius >= 0.0f) gfx::StF32(base, ea, nv);
  gfx::g_seen_mask.fetch_or(gfx::kMapAlwaysVis, std::memory_order_relaxed);
  if (t->log) {
    char buf[128];
    std::snprintf(buf, sizeof(buf), "MAP_LOD_ALWAYS_VISIBLE_RADIUS: %.3f -> %.3f", orig, nv);
    gfx::Log(buf);
  }
  return false;
}

// 4. MASSINSTANCE_VIS_MAX (sub_88F38C10): u32 at r4+228 -> 0x89062A64 & g_Gfx+586
inline bool n_88F38C10(PPCContext& ctx, uint8_t* base) {
  const auto* t = gfx::GetTweaks();
  if (!t) return false;
  uint32_t ea = ctx.r4.u32 + 228u;
  uint32_t orig = gfx::LdU32(base, ea);
  uint32_t nv = gfx::ScaleU32(orig, t->massinstance_scale, 32u);
  if (nv != orig) gfx::StU32(base, ea, nv);
  gfx::g_seen_mask.fetch_or(gfx::kMassInstMax, std::memory_order_relaxed);
  if (t->log) {
    char buf[128];
    std::snprintf(buf, sizeof(buf), "MASSINSTANCE_VIS_MAX: %u -> %u", orig, nv);
    gfx::Log(buf);
  }
  return false;
}

// 5. MASSINSTANCE_VIS_MAX_CUBEMAP (sub_88F3C110): u32 max at r4+228, float min_size at r4+312
inline bool n_88F3C110(PPCContext& ctx, uint8_t* base) {
  const auto* t = gfx::GetTweaks();
  if (!t) return false;
  uint32_t ea_max = ctx.r4.u32 + 228u;
  uint32_t ea_min = ctx.r4.u32 + 312u;
  uint32_t orig_max = gfx::LdU32(base, ea_max);
  float orig_min = gfx::LdF32(base, ea_min);
  uint32_t nv_max = gfx::ScaleU32(orig_max, t->cubemap_vis_scale, 0u);
  float nv_min = (t->cubemap_min_size > 0.0f) ? t->cubemap_min_size : orig_min;
  if (nv_max != orig_max) gfx::StU32(base, ea_max, nv_max);
  if (t->cubemap_min_size > 0.0f) gfx::StF32(base, ea_min, nv_min);
  gfx::g_seen_mask.fetch_or(gfx::kMassInstCube, std::memory_order_relaxed);
  if (t->log) {
    char buf[160];
    std::snprintf(buf, sizeof(buf), "MASSINSTANCE_VIS_MAX_CUBEMAP: max=%u->%u min_size=%.2f->%.2f",
                  orig_max, nv_max, orig_min, nv_min);
    gfx::Log(buf);
  }
  return false;
}

// 6. MAX_GRASS_BILLBOARD_PER_EDGE (sub_88F394E0): u32 at r4+228 -> 0x89062744 & g_Gfx+756
inline bool n_88F394E0(PPCContext& ctx, uint8_t* base) {
  const auto* t = gfx::GetTweaks();
  if (!t) return false;
  uint32_t ea = ctx.r4.u32 + 228u;
  uint32_t orig = gfx::LdU32(base, ea);
  uint32_t nv = gfx::ScaleU32(orig, t->grass_scale, 0u);
  if (nv != orig) gfx::StU32(base, ea, nv);
  gfx::g_seen_mask.fetch_or(gfx::kGrassPerEdge, std::memory_order_relaxed);
  if (t->log) {
    char buf[128];
    std::snprintf(buf, sizeof(buf), "MAX_GRASS_BILLBOARD_PER_EDGE: %u -> %u", orig, nv);
    gfx::Log(buf);
  }
  return false;
}

// 7-9. NBELTULTRANEAR (sub_88F3C9A0), NBELTNEAR (sub_88F3C960), NBELTFAR (sub_88F3C920)
inline bool n_88F3C9A0(PPCContext& ctx, uint8_t* base) {
  const auto* t = gfx::GetTweaks();
  if (!t) return false;
  uint32_t ea = ctx.r4.u32 + 228u;
  uint32_t orig = gfx::LdU32(base, ea);
  uint32_t nv = gfx::ScaleU32(orig, t->grass_scale, 0u);
  if (nv != orig) gfx::StU32(base, ea, nv);
  gfx::g_seen_mask.fetch_or(gfx::kBeltUltraNear, std::memory_order_relaxed);
  if (t->log) {
    char buf[128];
    std::snprintf(buf, sizeof(buf), "NBELTULTRANEAR: %u -> %u", orig, nv);
    gfx::Log(buf);
  }
  return false;
}

inline bool n_88F3C960(PPCContext& ctx, uint8_t* base) {
  const auto* t = gfx::GetTweaks();
  if (!t) return false;
  uint32_t ea = ctx.r4.u32 + 228u;
  uint32_t orig = gfx::LdU32(base, ea);
  uint32_t nv = gfx::ScaleU32(orig, t->grass_scale, 0u);
  if (nv != orig) gfx::StU32(base, ea, nv);
  gfx::g_seen_mask.fetch_or(gfx::kBeltNear, std::memory_order_relaxed);
  if (t->log) {
    char buf[128];
    std::snprintf(buf, sizeof(buf), "NBELTNEAR: %u -> %u", orig, nv);
    gfx::Log(buf);
  }
  return false;
}

inline bool n_88F3C920(PPCContext& ctx, uint8_t* base) {
  const auto* t = gfx::GetTweaks();
  if (!t) return false;
  uint32_t ea = ctx.r4.u32 + 228u;
  uint32_t orig = gfx::LdU32(base, ea);
  uint32_t nv = gfx::ScaleU32(orig, t->grass_scale, 0u);
  if (nv != orig) gfx::StU32(base, ea, nv);
  gfx::g_seen_mask.fetch_or(gfx::kBeltFar, std::memory_order_relaxed);
  if (t->log) {
    char buf[128];
    std::snprintf(buf, sizeof(buf), "NBELTFAR: %u -> %u", orig, nv);
    gfx::Log(buf);
  }
  return false;
}

// 10. GRASSENABLED (sub_88F3C680): u32 at r4+228
inline bool n_88F3C680(PPCContext& ctx, uint8_t* base) {
  const auto* t = gfx::GetTweaks();
  if (!t) return false;
  uint32_t ea = ctx.r4.u32 + 228u;
  uint32_t orig = gfx::LdU32(base, ea);
  uint32_t nv = (t->grass_enabled >= 0) ? uint32_t(t->grass_enabled ? 1u : 0u) : orig;
  if (nv != orig) gfx::StU32(base, ea, nv);
  if (t->log) {
    char buf[128];
    std::snprintf(buf, sizeof(buf), "GRASSENABLED: %u -> %u", orig, nv);
    gfx::Log(buf);
  }
  return false;
}

// 11. SETENVMAPRESOLUTIONS (sub_88F3A720): u32 player at r4+228, u32 opp at r4+308
inline bool n_88F3A720(PPCContext& ctx, uint8_t* base) {
  const auto* t = gfx::GetTweaks();
  if (!t) return false;
  uint32_t ea_p = ctx.r4.u32 + 228u;
  uint32_t ea_o = ctx.r4.u32 + 308u;
  uint32_t orig_p = gfx::LdU32(base, ea_p);
  uint32_t orig_o = gfx::LdU32(base, ea_o);
  uint32_t nv_p = (t->envmap_res_player > 0) ? uint32_t(t->envmap_res_player) : orig_p;
  uint32_t nv_o = (t->envmap_res_opp > 0) ? uint32_t(t->envmap_res_opp) : orig_o;
  if (nv_p != orig_p) gfx::StU32(base, ea_p, nv_p);
  if (nv_o != orig_o) gfx::StU32(base, ea_o, nv_o);
  gfx::g_seen_mask.fetch_or(gfx::kEnvMapRes, std::memory_order_relaxed);
  if (t->log) {
    char buf[144];
    std::snprintf(buf, sizeof(buf), "SETENVMAPRESOLUTIONS: player=%u->%u opp=%u->%u",
                  orig_p, nv_p, orig_o, nv_o);
    gfx::Log(buf);
  }
  return false;
}

// 12. SET_SHADOWS_RESOLUTION (sub_88F38C48): 4x u32 at r4+148, 228, 308, 388
inline bool n_88F38C48(PPCContext& ctx, uint8_t* base) {
  const auto* t = gfx::GetTweaks();
  if (!t) return false;
  const uint32_t offs[4] = {148u, 228u, 308u, 388u};
  uint32_t orig[4], nv[4];
  for (int i = 0; i < 4; ++i) {
    orig[i] = gfx::LdU32(base, ctx.r4.u32 + offs[i]);
    nv[i] = gfx::ScaleShadowRes(orig[i], t->shadow_res_scale);
    if (nv[i] != orig[i]) gfx::StU32(base, ctx.r4.u32 + offs[i], nv[i]);
  }
  gfx::g_seen_mask.fetch_or(gfx::kShadowRes, std::memory_order_relaxed);
  if (t->log) {
    char buf[176];
    std::snprintf(buf, sizeof(buf), "SET_SHADOWS_RESOLUTION: (%u,%u,%u,%u) -> (%u,%u,%u,%u)",
                  orig[0], orig[1], orig[2], orig[3], nv[0], nv[1], nv[2], nv[3]);
    gfx::Log(buf);
  }
  return false;
}

// 13. SET_SHADOW_CONFIG_MAX_CAST_DIST (sub_88F3E2E8): name at r4+80, float dist at r4+232
inline bool n_88F3E2E8(PPCContext& ctx, uint8_t* base) {
  const auto* t = gfx::GetTweaks();
  if (!t) return false;
  uint32_t ea = ctx.r4.u32 + 232u;
  float orig = gfx::LdF32(base, ea);
  float nv = orig * t->shadow_dist_scale;
  if (std::fabs(t->shadow_dist_scale - 1.0f) >= 1e-4f) gfx::StF32(base, ea, nv);
  if (t->log) {
    char name[48];
    gfx::CopyGuestCStr(base, ctx.r4.u32 + 80u, name, sizeof(name));
    char buf[160];
    std::snprintf(buf, sizeof(buf), "SET_SHADOW_CONFIG_MAX_CAST_DIST[%s]: %.2f -> %.2f", name, orig, nv);
    gfx::Log(buf);
  }
  return false;
}

// 14. SET_SHADOW_CONFIG_SLICES (sub_88F3E320): name at r4+80, (near, far, lambda) at r4+232, 312, 392.
// Only scale s[1] (far slice distance, e.g. 96m); keep s[0] (near clip) and s[2] (cascade split lambda [0..1]) intact!
inline bool n_88F3E320(PPCContext& ctx, uint8_t* base) {
  const auto* t = gfx::GetTweaks();
  if (!t) return false;
  const uint32_t offs[3] = {232u, 312u, 392u};
  float orig[3], nv[3];
  for (int i = 0; i < 3; ++i) {
    orig[i] = gfx::LdF32(base, ctx.r4.u32 + offs[i]);
    nv[i] = orig[i];
  }
  if (std::fabs(t->shadow_dist_scale - 1.0f) >= 1e-4f) {
    nv[1] = orig[1] * t->shadow_dist_scale;
    if (nv[1] < orig[0] + 1.0f) nv[1] = orig[0] + 1.0f;
    gfx::StF32(base, ctx.r4.u32 + offs[1], nv[1]);
  }
  if (t->log) {
    char name[48];
    gfx::CopyGuestCStr(base, ctx.r4.u32 + 80u, name, sizeof(name));
    char buf[192];
    std::snprintf(buf, sizeof(buf), "SET_SHADOW_CONFIG_SLICES[%s]: (%.1f,%.1f,%.2f) -> (%.1f,%.1f,%.2f)",
                  name, orig[0], orig[1], orig[2], nv[0], nv[1], nv[2]);
    gfx::Log(buf);
  }
  return false;
}

// 15. CAR_LOD_SCALE (sub_88F38BF0): float at r4+232 -> 0x89064E50 & g_Gfx+704
inline bool n_88F38BF0(PPCContext& ctx, uint8_t* base) {
  const auto* t = gfx::GetTweaks();
  if (!t) return false;
  uint32_t ea = ctx.r4.u32 + 232u;
  float orig = gfx::LdF32(base, ea);
  float nv = orig * t->car_lod_scale;
  if (std::fabs(t->car_lod_scale - 1.0f) >= 1e-4f) gfx::StF32(base, ea, nv);
  gfx::g_seen_mask.fetch_or(gfx::kCarLodScale, std::memory_order_relaxed);
  if (t->log) {
    char buf[128];
    std::snprintf(buf, sizeof(buf), "CAR_LOD_SCALE: %.4f -> %.4f", orig, nv);
    gfx::Log(buf);
  }
  return false;
}

// 16. ENABLEMOTIONVECTOR (sub_88F39590): u32 at r4+228 -> 0x8905F606
inline bool n_88F39590(PPCContext& ctx, uint8_t* base) {
  const auto* t = gfx::GetTweaks();
  if (!t) return false;
  uint32_t ea = ctx.r4.u32 + 228u;
  uint32_t orig = gfx::LdU32(base, ea);
  uint32_t nv = (t->motion_vector >= 0) ? uint32_t(t->motion_vector ? 1u : 0u) : orig;
  if (nv != orig) gfx::StU32(base, ea, nv);
  gfx::g_seen_mask.fetch_or(gfx::kMotionVec, std::memory_order_relaxed);
  if (t->log) {
    char buf[128];
    std::snprintf(buf, sizeof(buf), "ENABLEMOTIONVECTOR: %u -> %u", orig, nv);
    gfx::Log(buf);
  }
  return false;
}

// 17. SET_Z_FAR (sub_88F3C238): float at r4+232 -> g_Gfx+600 & camera far plane
inline bool n_88F3C238(PPCContext& ctx, uint8_t* base) {
  const auto* t = gfx::GetTweaks();
  if (!t) return false;
  uint32_t ea = ctx.r4.u32 + 232u;
  float orig = gfx::LdF32(base, ea);
  float nv = orig * t->z_far_scale;
  if (std::fabs(t->z_far_scale - 1.0f) >= 1e-4f) gfx::StF32(base, ea, nv);
  gfx::g_seen_mask.fetch_or(gfx::kZFar, std::memory_order_relaxed);
  if (t->log) {
    char buf[128];
    std::snprintf(buf, sizeof(buf), "SET_Z_FAR: %.1f -> %.1f", orig, nv);
    gfx::Log(buf);
  }
  return false;
}

// 18. TRAFFICMAXCOUNT (sub_88F3CE20): u32 at r4+228
inline bool n_88F3CE20(PPCContext& ctx, uint8_t* base) {
  const auto* t = gfx::GetTweaks();
  if (!t) return false;
  uint32_t ea = ctx.r4.u32 + 228u;
  uint32_t orig = gfx::LdU32(base, ea);
  uint32_t nv = (t->traffic_max >= 0) ? uint32_t(t->traffic_max) : orig;
  if (nv != orig) gfx::StU32(base, ea, nv);
  if (t->log) {
    char buf[128];
    std::snprintf(buf, sizeof(buf), "TRAFFICMAXCOUNT: %u -> %u", orig, nv);
    gfx::Log(buf);
  }
  return false;
}

// 19. GraphicsSettings::Apply (sub_88C575A8): r3 = g_Gfx struct.
// Logs full g_Gfx values and applies tweaks for any field whose INI setter did NOT run.
inline bool n_88C575A8(PPCContext& ctx, uint8_t* base) {
  const auto* t = gfx::GetTweaks();
  if (!t) return false;
  const uint32_t g = ctx.r3.u32;
  if (g == 0u) return false;
  if (!gfx::g_apply_done.exchange(true, std::memory_order_relaxed)) {
    const uint32_t seen = gfx::g_seen_mask.load(std::memory_order_relaxed);
    if (!(seen & gfx::kMassInstMax) && std::fabs(t->massinstance_scale - 1.0f) >= 1e-4f) {
      gfx::StU16(base, g + 586u, uint16_t(gfx::ScaleU32(gfx::LdU16(base, g + 586u), t->massinstance_scale, 32u)));
    }
    if (!(seen & gfx::kMassInstCube)) {
      if (std::fabs(t->cubemap_vis_scale - 1.0f) >= 1e-4f)
        gfx::StU16(base, g + 588u, uint16_t(gfx::ScaleU32(gfx::LdU16(base, g + 588u), t->cubemap_vis_scale, 0u)));
      if (t->cubemap_min_size > 0.0f)
        gfx::StF32(base, g + 592u, t->cubemap_min_size);
    }
    if (!(seen & gfx::kLodFactor) && std::fabs(t->lod_scale - 1.0f) >= 1e-4f)
      gfx::StF32(base, g + 596u, gfx::LdF32(base, g + 596u) * t->lod_scale);
    if (!(seen & gfx::kZFar) && std::fabs(t->z_far_scale - 1.0f) >= 1e-4f)
      gfx::StF32(base, g + 600u, gfx::LdF32(base, g + 600u) * t->z_far_scale);
    if (!(seen & gfx::kMapLodScale) && std::fabs(t->map_lod_scale - 1.0f) >= 1e-4f)
      gfx::StF32(base, g + 604u, gfx::LdF32(base, g + 604u) * t->map_lod_scale);
    if (!(seen & gfx::kMapAlwaysVis) && t->map_always_vis_radius >= 0.0f)
      gfx::StF32(base, g + 608u, t->map_always_vis_radius);
    if (!(seen & gfx::kBeltUltraNear) && std::fabs(t->grass_scale - 1.0f) >= 1e-4f)
      gfx::StU16(base, g + 614u, uint16_t(gfx::ScaleU32(gfx::LdU16(base, g + 614u), t->grass_scale, 0u)));
    if (!(seen & gfx::kBeltNear) && std::fabs(t->grass_scale - 1.0f) >= 1e-4f)
      gfx::StU16(base, g + 616u, uint16_t(gfx::ScaleU32(gfx::LdU16(base, g + 616u), t->grass_scale, 0u)));
    if (!(seen & gfx::kBeltFar) && std::fabs(t->grass_scale - 1.0f) >= 1e-4f)
      gfx::StU16(base, g + 618u, uint16_t(gfx::ScaleU32(gfx::LdU16(base, g + 618u), t->grass_scale, 0u)));
    if (!(seen & gfx::kEnvMapRes)) {
      if (t->envmap_res_player > 0) gfx::StU16(base, g + 700u, uint16_t(t->envmap_res_player));
      if (t->envmap_res_opp > 0) gfx::StU16(base, g + 702u, uint16_t(t->envmap_res_opp));
    }
    if (!(seen & gfx::kCarLodScale) && std::fabs(t->car_lod_scale - 1.0f) >= 1e-4f)
      gfx::StF32(base, g + 704u, gfx::LdF32(base, g + 704u) * t->car_lod_scale);
    if (!(seen & gfx::kShadowRes) && std::fabs(t->shadow_res_scale - 1.0f) >= 1e-4f) {
      for (uint32_t off = 742u; off <= 748u; off += 2u)
        gfx::StU16(base, g + off, uint16_t(gfx::ScaleShadowRes(gfx::LdU16(base, g + off), t->shadow_res_scale)));
    }
    if (!(seen & gfx::kGrassPerEdge) && std::fabs(t->grass_scale - 1.0f) >= 1e-4f)
      gfx::StU16(base, g + 756u, uint16_t(gfx::ScaleU32(gfx::LdU16(base, g + 756u), t->grass_scale, 0u)));
    gfx::g_seen_mask.fetch_or(0x3FFFu, std::memory_order_relaxed);
  }
  if (t->log) {
    char buf[320];
    std::snprintf(
        buf, sizeof(buf),
        "GraphicsSettings::Apply: lod=%.3f map_lod=%.3f vis_r=%.1f mass=%u cube=%u(min=%.1f) "
        "grass=%u belts=(%u,%u,%u) env=(%u,%u) car_lod=%.3f shd=(%u,%u,%u,%u) zfar=%.1f",
        gfx::LdF32(base, g + 596u), gfx::LdF32(base, g + 604u), gfx::LdF32(base, g + 608u),
        gfx::LdU16(base, g + 586u), gfx::LdU16(base, g + 588u), gfx::LdF32(base, g + 592u),
        gfx::LdU16(base, g + 756u), gfx::LdU16(base, g + 614u), gfx::LdU16(base, g + 616u),
        gfx::LdU16(base, g + 618u), gfx::LdU16(base, g + 700u), gfx::LdU16(base, g + 702u),
        gfx::LdF32(base, g + 704u), gfx::LdU16(base, g + 742u), gfx::LdU16(base, g + 744u),
        gfx::LdU16(base, g + 746u), gfx::LdU16(base, g + 748u), gfx::LdF32(base, g + 600u));
    gfx::Log(buf);
  }
  return false;
}

// 20. RenderPipeline init (sub_88F484C0, runs right before sub_88F4E9C8 allocates RTs).
// Fallback: if neither INI setters nor GraphicsSettings::Apply touched a .data global,
// apply our tweaks directly to .data before RT allocation, and log all live .data globals.
inline bool n_88F484C0(PPCContext& ctx, uint8_t* base) {
  gfx::g_render_pipeline_ea.store(ctx.r3.u32, std::memory_order_release);
  const auto* t = gfx::GetTweaks();
  if (!t) return false;
  if (!gfx::g_pipe_done.exchange(true, std::memory_order_relaxed)) {
    const uint32_t seen = gfx::g_seen_mask.load(std::memory_order_relaxed);
    if (!(seen & gfx::kLodFactor) && std::fabs(t->lod_scale - 1.0f) >= 1e-4f)
      gfx::StF32(base, 0x89065A5Cu, gfx::LdF32(base, 0x89065A5Cu) * t->lod_scale);
    if (!(seen & gfx::kMapLodScale) && std::fabs(t->map_lod_scale - 1.0f) >= 1e-4f)
      gfx::StF32(base, 0x89062248u, gfx::LdF32(base, 0x89062248u) * t->map_lod_scale);
    if (!(seen & gfx::kMapAlwaysVis) && t->map_always_vis_radius >= 0.0f)
      gfx::StF32(base, 0x8906224Cu, t->map_always_vis_radius);
    if (!(seen & gfx::kMassInstMax) && std::fabs(t->massinstance_scale - 1.0f) >= 1e-4f)
      gfx::StU32(base, 0x89062A64u, gfx::ScaleU32(gfx::LdU32(base, 0x89062A64u), t->massinstance_scale, 32u));
    if (!(seen & gfx::kMassInstCube)) {
      if (std::fabs(t->cubemap_vis_scale - 1.0f) >= 1e-4f)
        gfx::StU32(base, 0x89062A68u, gfx::ScaleU32(gfx::LdU32(base, 0x89062A68u), t->cubemap_vis_scale, 0u));
      if (t->cubemap_min_size > 0.0f)
        gfx::StF32(base, 0x8906299Cu, t->cubemap_min_size);
    }
    if (!(seen & gfx::kGrassPerEdge) && std::fabs(t->grass_scale - 1.0f) >= 1e-4f)
      gfx::StU32(base, 0x89062744u, gfx::ScaleU32(gfx::LdU32(base, 0x89062744u), t->grass_scale, 0u));
    if (!(seen & gfx::kEnvMapRes)) {
      if (t->envmap_res_player > 0) gfx::StU32(base, 0x89064B2Cu, uint32_t(t->envmap_res_player));
      if (t->envmap_res_opp > 0) gfx::StU32(base, 0x89064B30u, uint32_t(t->envmap_res_opp));
    }
    if (!(seen & gfx::kShadowRes) && std::fabs(t->shadow_res_scale - 1.0f) >= 1e-4f) {
      for (uint32_t a = 0x89064B34u; a <= 0x89064B40u; a += 4u)
        gfx::StU32(base, a, gfx::ScaleShadowRes(gfx::LdU32(base, a), t->shadow_res_scale));
    }
    if (!(seen & gfx::kCarLodScale) && std::fabs(t->car_lod_scale - 1.0f) >= 1e-4f)
      gfx::StF32(base, 0x89064E50u, gfx::LdF32(base, 0x89064E50u) * t->car_lod_scale);
    if (!(seen & gfx::kMotionVec) && t->motion_vector >= 0)
      gfx::StU8(base, 0x8905F606u, uint8_t(t->motion_vector ? 1u : 0u));
    if (t->log) {
      char buf[320];
      std::snprintf(
          buf, sizeof(buf),
          "RenderPipelineInit(.data, seen=0x%X): lod=%.3f map_lod=%.3f vis_r=%.1f mass=%u cube=%u(min=%.1f) "
          "grass=%u env=(%u,%u) car_lod=%.3f shd=(%u,%u,%u,%u) mv=%u",
          seen, gfx::LdF32(base, 0x89065A5Cu), gfx::LdF32(base, 0x89062248u), gfx::LdF32(base, 0x8906224Cu),
          gfx::LdU32(base, 0x89062A64u), gfx::LdU32(base, 0x89062A68u), gfx::LdF32(base, 0x8906299Cu),
          gfx::LdU32(base, 0x89062744u), gfx::LdU32(base, 0x89064B2Cu), gfx::LdU32(base, 0x89064B30u),
          gfx::LdF32(base, 0x89064E50u), gfx::LdU32(base, 0x89064B34u), gfx::LdU32(base, 0x89064B38u),
          gfx::LdU32(base, 0x89064B3Cu), gfx::LdU32(base, 0x89064B40u), uint32_t(gfx::LdU8(base, 0x8905F606u)));
      gfx::Log(buf);
    }
  }
  return false;
}

// 21. Per-frame world LOD controller (sub_88F47988, called once/frame by sub_88E650E8).
// Drives g_edRender->lod_scale (0x893D6AC4) and lod_scale_sq (0x893D6AC8), which all 10 world/prop/
// foliage/shadow LOD & culling functions read every frame (sub_88FF7300, sub_88FF7298, sub_88D4CD30,
// sub_88ADFAC8, sub_88ADF408, sub_88ADD9C8, sub_88ADAA70, sub_88AEC680, sub_881CCB00, sub_8829DC30).
inline bool n_88F47988(PPCContext& ctx, uint8_t* base) {
  (void)ctx;
  const auto* t = gfx::GetTweaks();
  if (!t) return false;
  const float base_s = (t->render_lod_scale > 0.1f) ? t->render_lod_scale : 1.0f;
  const float max_s = (t->render_lod_max > base_s + 1e-3f) ? t->render_lod_max : base_s;
  if (std::fabs(base_s - 1.0f) < 1e-4f && std::fabs(max_s - 1.0f) < 1e-4f) {
    return false;  // 100% stock Xbox 360 behavior
  }
  static float cur_s = 0.0f;
  static float ema_ms = 33.3f;
  static std::chrono::steady_clock::time_point prev_tp{};
  static uint32_t frame_cnt = 0;
  if (cur_s <= 0.0f) cur_s = base_s;

  if (max_s > base_s + 1e-3f) {
    const auto now = std::chrono::steady_clock::now();
    if (prev_tp.time_since_epoch().count() != 0) {
      const float dt_ms = std::chrono::duration<float, std::milli>(now - prev_tp).count();
      if (dt_ms > 5.0f && dt_ms < 150.0f) {
        ema_ms = ema_ms * 0.88f + dt_ms * 0.12f;
        const float target_ms = gfx::GetTargetFrameMs();
        const float hi_ms = target_ms * 1.045f;  // 34.8ms @ 30fps, 17.4ms @ 60fps
        const float lo_ms = target_ms * 1.008f;  // 33.6ms @ 30fps, 16.8ms @ 60fps
        if (ema_ms > hi_ms) {
          cur_s += 0.030f;
          if (cur_s > max_s) cur_s = max_s;
        } else if (ema_ms < lo_ms) {
          cur_s -= 0.004f;
          if (cur_s < base_s) cur_s = base_s;
        }
      }
    }
    prev_tp = now;
  } else {
    cur_s = base_s;
  }

  gfx::StF32(base, 0x893D6AC4u, cur_s);
  gfx::StF32(base, 0x893D6AC8u, cur_s * cur_s);

  if (t->log && (++frame_cnt == 1u || (frame_cnt % 300u) == 0u)) {
    char buf[128];
    std::snprintf(buf, sizeof(buf), "g_edRender LOD scale: %.3f (sq=%.3f, ema=%.1fms, range=%.2f..%.2f)",
                  cur_s, cur_s * cur_s, ema_ms, base_s, max_s);
    gfx::Log(buf);
  }
  return true;
}

// 22. Per-pass render rate throttling (tdu2_render_rates, modeled after gtav-nx gtav_render_rates.cpp).
// Intercepts edRender::ExecuteRenderPasses (sub_889EE430) and edRender::BuildRenderPassJobs (sub_889EE4F0).
// Uses TDU2's native pass table at g_RenderPipeline + 0x1664C (86 entries x 44 bytes: +0 = edRenderPass*,
// +20 = pass name C-string; edRenderPass+8 = uint8_t enabled).
// Temporarily masks off throttled passes right before TDU2 collects active passes and restores the exact
// original enabled bytes immediately after, so TDU2's own pass enable/disable state is never corrupted.
namespace gfx {

struct SavedPassMask {
  uint32_t pass_ea[86];
  uint8_t orig_en[86];
  uint32_t count = 0;
};

inline bool ShouldSkipPass(uint32_t idx, uint32_t frame, const Tdu2GfxTweaks* t) {
  // Always let the first 30 frames render every pass so all RTs/cubemaps/shadows initialize cleanly.
  if (frame < 30u) return false;
  // NOISE_COMP(0), NOISE_ASS(1), OCEAN_NMAP(2): staggered phase +1
  if (idx <= 2u) {
    const int32_t n = t->ocean_every;
    if (n == 0) return true;
    if (n > 1) return ((frame + 1u) % uint32_t(n)) != 0u;
    return false;
  }
  // RT SHADOW MEDIUM CLR(9) + RT SHADOW MEDIUM(10): paired so shadow map is never cleared without redraw
  if (idx == 9u || idx == 10u) {
    const int32_t n = t->shadow_med_every;
    if (n == 0) return true;
    if (n > 1) return (frame % uint32_t(n)) != 0u;
    return false;
  }
  // RT SHADOW FAR CLR(11) + RT SHADOW FAR(12): paired, staggered phase +1
  if (idx == 11u || idx == 12u) {
    const int32_t n = t->shadow_far_every;
    if (n == 0) return true;
    if (n > 1) return ((frame + 1u) % uint32_t(n)) != 0u;
    return false;
  }
  // ENVMAP_POSX..NEGZ (15..32) + SKYENVMAP (33): staggered phase +2
  if (idx >= 15u && idx <= 33u) {
    const int32_t n = t->envmap_every;
    if (n == 0) return true;
    if (n > 1) return ((frame + 2u) % uint32_t(n)) != 0u;
    return false;
  }
  // ZPREPASS_CAR_OPPOSANT(42), ZPREPASS_CAR(43), ZPREPASS(44)
  if (idx >= 42u && idx <= 44u) {
    if (t->zprepass_enabled == 0) return true;
    return false;
  }
  // REFLECT 2D(50), REFLECT FOR ACTORS 1ST LAYER(51): staggered phase +1
  if (idx == 50u || idx == 51u) {
    const int32_t n = t->reflect_2d_every;
    if (n == 0) return true;
    if (n > 1) return ((frame + 1u) % uint32_t(n)) != 0u;
    return false;
  }
  // REFLECT FOR ACTORS 2ND LAYER(52)
  if (idx == 52u) {
    if (t->reflect_layer2 == 0) return true;
    return false;
  }
  return false;
}

inline bool AnyPassRateActive(const Tdu2GfxTweaks* t) {
  return t->pass_log || t->shadow_med_every != 1 || t->shadow_far_every != 1 ||
         t->envmap_every != 1 || t->ocean_every != 1 || t->reflect_2d_every != 1 ||
         t->reflect_layer2 == 0 || t->zprepass_enabled == 0;
}

inline void ApplyPassRates(uint8_t* base, const Tdu2GfxTweaks* t, SavedPassMask& saved, const char* caller_tag) {
  static std::atomic<uint32_t> s_frame{0};
  const uint32_t frame = s_frame.fetch_add(1u, std::memory_order_relaxed);
  uint32_t pipe_ea = g_render_pipeline_ea.load(std::memory_order_acquire);
  if (pipe_ea == 0u) pipe_ea = 0x890D24D0u;  // static g_RenderPipeline fallback
  const uint32_t table_ea = pipe_ea + 0x1664Cu;

  const bool do_log = t->pass_log && (frame == 400u || frame == 1400u || frame == 2400u);
  if (do_log) {
    char hdr[128];
    std::snprintf(hdr, sizeof(hdr), "PassAudit(%s frame=%u pipe=0x%08X):", caller_tag, frame, pipe_ea);
    Log(hdr);
  }

  for (uint32_t idx = 0; idx < 86u; ++idx) {
    const uint32_t desc_ea = table_ea + idx * 44u;
    const uint32_t pass_ea = LdU32(base, desc_ea);
    if (pass_ea < 0x00010000u || pass_ea >= 0xA0000000u || (pass_ea & 3u) != 0u) continue;
    const uint8_t en = LdU8(base, pass_ea + 8u);
    const bool skip = (en != 0u) && ShouldSkipPass(idx, frame, t);
    if (do_log && en != 0u) {
      const uint32_t name_ea = LdU32(base, desc_ea + 20u);
      char name[48];
      if (name_ea >= 0x88000000u && name_ea < 0x89000000u)
        CopyGuestCStr(base, name_ea, name, sizeof(name));
      else
        std::snprintf(name, sizeof(name), "(0x%08X)", name_ea);
      const uint32_t ptype = LdU32(base, pass_ea + 4u);
      uint32_t items = 0u;
      const uint32_t cont_ea = LdU32(base, pass_ea + 136u);
      if (cont_ea >= 0x00010000u && cont_ea < 0xA0000000u && (cont_ea & 3u) == 0u) {
        const uint32_t vbeg = LdU32(base, cont_ea + 36u);
        const uint32_t vend = LdU32(base, cont_ea + 40u);
        if (vend >= vbeg && (vend - vbeg) < 0x100000u) items = (vend - vbeg) >> 2;
      }
      char line[160];
      std::snprintf(line, sizeof(line), "  pass[%2u] %-30s type=%u items=%u%s",
                    idx, name, ptype, items, skip ? " [THROTTLED]" : "");
      Log(line);
    }
    if (skip) {
      saved.pass_ea[saved.count] = pass_ea;
      saved.orig_en[saved.count] = en;
      ++saved.count;
      StU8(base, pass_ea + 8u, 0u);
    }
  }
}

inline void RestorePassRates(uint8_t* base, const SavedPassMask& saved) {
  for (uint32_t i = 0; i < saved.count; ++i) {
    StU8(base, saved.pass_ea[i] + 8u, saved.orig_en[i]);
  }
}

}  // namespace gfx

[[gnu::always_inline]] inline bool n_889EE4F0(PPCContext& ctx, uint8_t* base) {
  thread_local bool in_hook = false;
  if (in_hook) return false;
  const auto* t = gfx::GetTweaks();
  if (!t || !gfx::AnyPassRateActive(t)) return false;
  gfx::SavedPassMask saved{};
  gfx::ApplyPassRates(base, t, saved, "MT");
  if (saved.count == 0u) return false;
  in_hook = true;
  __imp__sub_889EE4F0(ctx, base);
  in_hook = false;
  gfx::RestorePassRates(base, saved);
  return true;
}

[[gnu::always_inline]] inline bool n_889EE430(PPCContext& ctx, uint8_t* base) {
  thread_local bool in_hook = false;
  if (in_hook) return false;
  const auto* t = gfx::GetTweaks();
  if (!t || !gfx::AnyPassRateActive(t)) return false;
  gfx::SavedPassMask saved{};
  gfx::ApplyPassRates(base, t, saved, "Sync");
  if (saved.count == 0u) return false;
  in_hook = true;
  __imp__sub_889EE430(ctx, base);
  in_hook = false;
  gfx::RestorePassRates(base, saved);
  return true;
}

}  // namespace tdu2::natives
