// Auto-generated TDU2 D3D9LTCG 2.0.11626.0 hook bindings for renut_TestDrive2_DLL.
// Compiled into renut_TestDrive2_DLL (local symbols per port 691 on Switch; DLL on PC).
#include <atomic>
#include <cstddef>
#include <cstdint>
#include <rex/hook.h>
#include <rex/ppc.h>
#include "tdu2_renut_bridge.h"
#if defined(_WIN32)
#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>
#endif

REX_EXTERN(__imp__sub_88F116E0);

#if !defined(_WIN32)
// On Switch, shader probing is disabled; generated code for sub_8839C1F8/sub_8839BD90 references this symbol.
extern "C" void Tdu2ProbeShader(const uint8_t*, uint32_t, bool) {}
#endif

namespace {
#if defined(_MSC_VER)
#define TDU2_NOINLINE_COLD __declspec(noinline)
#else
#define TDU2_NOINLINE_COLD [[gnu::noinline, gnu::cold]]
#endif

// 0 = uninitialized, 1 = initialized & inactive, >1 = active HookTable pointer.
std::atomic<uintptr_t> g_table_state{0};

TDU2_NOINLINE_COLD const tdu2::renut_bridge::HookTable* InitTableSlow(uintptr_t cur) {
  if (cur == 1u) return nullptr;
#if defined(_WIN32)
  HMODULE exe = GetModuleHandleW(nullptr);
  if (!exe) return nullptr;
  using GetFn = const tdu2::renut_bridge::HookTable* (*)();
  using SetFreeFn = void (*)(tdu2::renut_bridge::GuestFn);
  if (auto set_free = reinterpret_cast<SetFreeFn>(GetProcAddress(exe, "RenutTdu2_SetXMemFree"))) {
    set_free(&__imp__sub_88F116E0);
  }
  auto fn = reinterpret_cast<GetFn>(GetProcAddress(exe, "RenutTdu2_GetHookTable"));
  const auto* t = fn ? fn() : nullptr;
#else
  RenutTdu2_SetXMemFree(&__imp__sub_88F116E0);
  const auto* t = RenutTdu2_GetHookTable();
#endif
  if (t && t->is_active && t->is_active()) {
    g_table_state.store(reinterpret_cast<uintptr_t>(t), std::memory_order_release);
    return t;
  }
  g_table_state.store(1u, std::memory_order_release);
  return nullptr;
}

inline const tdu2::renut_bridge::HookTable* GetActiveTable() {
  const uintptr_t s = g_table_state.load(std::memory_order_acquire);
  if (s > 1u) [[likely]] {
    return reinterpret_cast<const tdu2::renut_bridge::HookTable*>(s);
  }
  return InitTableSlow(s);
}

struct KeepNV {
  PPCContext& ctx;
  PPCRegister gpr[18];
  PPCRegister fpr[18];
  explicit KeepNV(PPCContext& c) : ctx(c) {
    auto* g = &ctx.r14; auto* f = &ctx.f14;
    for (int i = 0; i < 18; ++i) { gpr[i] = g[i]; fpr[i] = f[i]; }
  }
  ~KeepNV() {
    auto* g = &ctx.r14; auto* f = &ctx.f14;
    for (int i = 0; i < 18; ++i) { g[i] = gpr[i]; f[i] = fpr[i]; }
  }
};

TDU2_NOINLINE_COLD void CallFallback(tdu2::renut_bridge::GuestFn orig, PPCContext& ctx, uint8_t* base) {
  KeepNV keep_(ctx);
  orig(ctx, base);
}
}  // namespace

#define TDU2_HOOK(sub_name, field_expr) \
  REX_EXTERN(__imp__##sub_name); \
  extern "C" REX_FUNC(sub_name) { \
    const auto* t_ = GetActiveTable(); \
    if (t_ && (t_->field_expr)) [[likely]] { \
      (t_->field_expr)(ctx, base); \
      return; \
    } \
    CallFallback(&__imp__##sub_name, ctx, base); \
  }

// Core D3D9LTCG 2.0.11626.0 hooks
TDU2_HOOK(sub_883903C0, direct3d_create_device);
TDU2_HOOK(sub_883AE250, device_swap);
TDU2_HOOK(sub_883AE8F8, device_present);
TDU2_HOOK(sub_88399950, device_set_gamma_ramp);
TDU2_HOOK(sub_88399A38, device_set_pwl_gamma);
TDU2_HOOK(sub_88390708, device_set_screen_extent_query_mode);
TDU2_HOOK(sub_883AB590, device_block_until_idle);
TDU2_HOOK(sub_883B1090, device_init_api_state);
TDU2_HOOK(sub_883B1300, device_init_pp);
TDU2_HOOK(sub_883B1850, device_xenon_init);
TDU2_HOOK(sub_883AACE0, device_kick_off);
TDU2_HOOK(sub_883AB0C0, device_block_on_fence);
TDU2_HOOK(sub_883AB6F8, device_is_fence_pending);
TDU2_HOOK(sub_88390008, blocker_check);
TDU2_HOOK(sub_883934D8, create_texture);
TDU2_HOOK(sub_883935F8, create_surface);
TDU2_HOOK(sub_883930E8, get_surface_level);
TDU2_HOOK(sub_883947F0, create_vertex_buffer);
TDU2_HOOK(sub_88394AD8, create_index_buffer);
TDU2_HOOK(sub_88394600, resource_add_ref);
TDU2_HOOK(sub_88394678, resource_release);
TDU2_HOOK(sub_88393FF0, lock_resource);
TDU2_HOOK(sub_88394328, unlock_resource);
TDU2_HOOK(sub_8839BD90, create_pixel_shader);
TDU2_HOOK(sub_8839C1F8, create_vertex_shader);
TDU2_HOOK(sub_8839C710, create_vertex_decl);
TDU2_HOOK(sub_8839BEC8, set_pixel_shader);
TDU2_HOOK(sub_8839C330, set_vertex_shader);
// sub_8839C538 is D3DDevice_SetFVF (leave unhooked so it populates +0x3050); sub_8839C590 is SetVertexDeclaration.
TDU2_HOOK(sub_8839C590, set_vertex_decl);
TDU2_HOOK(sub_883A76E8, begin_vertices);
TDU2_HOOK(sub_883A7B80, end_vertices);
TDU2_HOOK(sub_883A7B90, draw_vertices_up);
TDU2_HOOK(sub_883A8190, draw_vertices);
TDU2_HOOK(sub_883A8580, draw_indexed_vertices);
TDU2_HOOK(sub_883B0D98, clear);
TDU2_HOOK(sub_883B0E58, clear_f);
TDU2_HOOK(sub_883AC948, resolve);
TDU2_HOOK(sub_883AEDF8, begin_tiling);
TDU2_HOOK(sub_883AF160, end_tiling);
TDU2_HOOK(sub_883938C8, set_texture);
TDU2_HOOK(sub_883989B8, set_stream_source);
TDU2_HOOK(sub_88398B60, set_indices);
TDU2_HOOK(sub_88398C30, set_render_target);
TDU2_HOOK(sub_88398F80, set_depth_stencil);
TDU2_HOOK(sub_88399258, set_surfaces);
TDU2_HOOK(sub_883988B0, set_viewport);
TDU2_HOOK(sub_883960E0, set_viewport_f);
TDU2_HOOK(sub_88398790, set_scissor_rect);
TDU2_HOOK(sub_883AEC88, set_predication);
TDU2_HOOK(sub_8839BA98, set_vs_const_b);
TDU2_HOOK(sub_8839BAF0, set_ps_const_b);
TDU2_HOOK(sub_8839B958, set_vs_const_i);
TDU2_HOOK(sub_8839B9B8, set_ps_const_i);
TDU2_HOOK(sub_8839CB48, set_gpr_alloc);

// Render state getters & setters (0x8901E2F8, [10..100])
TDU2_HOOK(sub_88396AE8, set_render_state[10]);
TDU2_HOOK(sub_88396B20, get_render_state[10]);
TDU2_HOOK(sub_88396B58, set_render_state[11]);
TDU2_HOOK(sub_88396B80, get_render_state[11]);
TDU2_HOOK(sub_88396B28, set_render_state[12]);
TDU2_HOOK(sub_88396B48, get_render_state[12]);
TDU2_HOOK(sub_88396368, set_render_state[13]);
TDU2_HOOK(sub_88396388, get_render_state[13]);
TDU2_HOOK(sub_88396338, set_render_state[14]);
TDU2_HOOK(sub_88396358, get_render_state[14]);
TDU2_HOOK(sub_88396448, set_render_state[15]);
TDU2_HOOK(sub_883964C8, get_render_state[15]);
TDU2_HOOK(sub_883967D8, set_render_state[16]);
TDU2_HOOK(sub_88396860, get_render_state[16]);
TDU2_HOOK(sub_88396908, set_render_state[17]);
TDU2_HOOK(sub_88396998, get_render_state[17]);
TDU2_HOOK(sub_88396568, set_render_state[18]);
TDU2_HOOK(sub_883965E8, get_render_state[18]);
TDU2_HOOK(sub_883965F8, set_render_state[19]);
TDU2_HOOK(sub_88396678, get_render_state[19]);
TDU2_HOOK(sub_883964D8, set_render_state[20]);
TDU2_HOOK(sub_88396558, get_render_state[20]);
TDU2_HOOK(sub_883966F8, set_render_state[21]);
TDU2_HOOK(sub_88396758, get_render_state[21]);
TDU2_HOOK(sub_88396768, set_render_state[22]);
TDU2_HOOK(sub_883967C8, get_render_state[22]);
TDU2_HOOK(sub_88396688, set_render_state[23]);
TDU2_HOOK(sub_883966E8, get_render_state[23]);
TDU2_HOOK(sub_88396398, set_render_state[24]);
TDU2_HOOK(sub_883963C0, get_render_state[24]);
TDU2_HOOK(sub_88396870, set_render_state[25]);
TDU2_HOOK(sub_883968A8, get_render_state[25]);
TDU2_HOOK(sub_883968D8, set_render_state[26]);
TDU2_HOOK(sub_883968F8, get_render_state[26]);
TDU2_HOOK(sub_88396B90, set_render_state[27]);
TDU2_HOOK(sub_88396BC8, get_render_state[27]);
TDU2_HOOK(sub_88396BD0, set_render_state[28]);
TDU2_HOOK(sub_88396BF8, get_render_state[28]);
TDU2_HOOK(sub_88396C38, set_render_state[29]);
TDU2_HOOK(sub_88396C60, get_render_state[29]);
TDU2_HOOK(sub_88396C70, set_render_state[30]);
TDU2_HOOK(sub_88396C98, get_render_state[30]);
TDU2_HOOK(sub_88396CA8, set_render_state[31]);
TDU2_HOOK(sub_88396CC8, get_render_state[31]);
TDU2_HOOK(sub_88396C08, set_render_state[32]);
TDU2_HOOK(sub_88396C28, get_render_state[32]);
TDU2_HOOK(sub_88396DA8, set_render_state[33]);
TDU2_HOOK(sub_88396DC0, get_render_state[33]);
TDU2_HOOK(sub_88396DC8, set_render_state[34]);
TDU2_HOOK(sub_88396DE0, get_render_state[34]);
TDU2_HOOK(sub_88396DE8, set_render_state[35]);
TDU2_HOOK(sub_88396E00, get_render_state[35]);
TDU2_HOOK(sub_88396D08, set_render_state[36]);
TDU2_HOOK(sub_88396D30, get_render_state[36]);
TDU2_HOOK(sub_88396D40, set_render_state[37]);
TDU2_HOOK(sub_88396D68, get_render_state[37]);
TDU2_HOOK(sub_88396D78, set_render_state[38]);
TDU2_HOOK(sub_88396D98, get_render_state[38]);
TDU2_HOOK(sub_88396CD8, set_render_state[39]);
TDU2_HOOK(sub_88396CF8, get_render_state[39]);
TDU2_HOOK(sub_88396E08, set_render_state[40]);
TDU2_HOOK(sub_88396E20, get_render_state[40]);
TDU2_HOOK(sub_88396E28, set_render_state[41]);
TDU2_HOOK(sub_88396E40, get_render_state[41]);
TDU2_HOOK(sub_88396E48, set_render_state[42]);
TDU2_HOOK(sub_88396E60, get_render_state[42]);
TDU2_HOOK(sub_88396E68, set_render_state[43]);
TDU2_HOOK(sub_88396EB0, get_render_state[43]);
TDU2_HOOK(sub_883971A8, set_render_state[44]);
TDU2_HOOK(sub_883971F0, get_render_state[44]);
TDU2_HOOK(sub_88397200, set_render_state[45]);
TDU2_HOOK(sub_88397240, get_render_state[45]);
TDU2_HOOK(sub_88397198, set_render_state[46]);
TDU2_HOOK(sub_883971A0, get_render_state[46]);
TDU2_HOOK(sub_88397250, set_render_state[47]);
TDU2_HOOK(sub_88397290, get_render_state[47]);
TDU2_HOOK(sub_88397048, set_render_state[48]);
TDU2_HOOK(sub_88397068, get_render_state[48]);
TDU2_HOOK(sub_88397078, set_render_state[49]);
TDU2_HOOK(sub_88397090, get_render_state[49]);
TDU2_HOOK(sub_88396EC0, set_render_state[50]);
TDU2_HOOK(sub_88396ED0, get_render_state[50]);
TDU2_HOOK(sub_88396ED8, set_render_state[51]);
TDU2_HOOK(sub_88396F80, get_render_state[51]);
TDU2_HOOK(sub_88396FA0, set_render_state[52]);
TDU2_HOOK(sub_88397038, get_render_state[52]);
TDU2_HOOK(sub_88397098, set_render_state[53]);
TDU2_HOOK(sub_883970D0, get_render_state[53]);
TDU2_HOOK(sub_883970D8, set_render_state[54]);
TDU2_HOOK(sub_88397110, get_render_state[54]);
TDU2_HOOK(sub_88397118, set_render_state[55]);
TDU2_HOOK(sub_88397150, get_render_state[55]);
TDU2_HOOK(sub_88397158, set_render_state[56]);
TDU2_HOOK(sub_88397190, get_render_state[56]);
TDU2_HOOK(sub_88397AB8, set_render_state[57]);
TDU2_HOOK(sub_88397AE0, get_render_state[57]);
TDU2_HOOK(sub_88397A48, set_render_state[58]);
TDU2_HOOK(sub_88397A70, get_render_state[58]);
TDU2_HOOK(sub_88397A80, set_render_state[59]);
TDU2_HOOK(sub_88397AA8, get_render_state[59]);
TDU2_HOOK(sub_88397320, set_render_state[60]);
TDU2_HOOK(sub_88397580, get_render_state[60]);
TDU2_HOOK(sub_88397340, set_render_state[61]);
TDU2_HOOK(sub_88397590, get_render_state[61]);
TDU2_HOOK(sub_88397368, set_render_state[62]);
TDU2_HOOK(sub_883975A0, get_render_state[62]);
TDU2_HOOK(sub_88397390, set_render_state[63]);
TDU2_HOOK(sub_883975B0, get_render_state[63]);
TDU2_HOOK(sub_883973B8, set_render_state[64]);
TDU2_HOOK(sub_883975C0, get_render_state[64]);
TDU2_HOOK(sub_883973E0, set_render_state[65]);
TDU2_HOOK(sub_883975D0, get_render_state[65]);
TDU2_HOOK(sub_88397408, set_render_state[66]);
TDU2_HOOK(sub_883975E0, get_render_state[66]);
TDU2_HOOK(sub_88397430, set_render_state[67]);
TDU2_HOOK(sub_883975F0, get_render_state[67]);
TDU2_HOOK(sub_88397450, set_render_state[68]);
TDU2_HOOK(sub_88397600, get_render_state[68]);
TDU2_HOOK(sub_88397470, set_render_state[69]);
TDU2_HOOK(sub_88397610, get_render_state[69]);
TDU2_HOOK(sub_88397498, set_render_state[70]);
TDU2_HOOK(sub_88397620, get_render_state[70]);
TDU2_HOOK(sub_883974C0, set_render_state[71]);
TDU2_HOOK(sub_88397630, get_render_state[71]);
TDU2_HOOK(sub_883974E8, set_render_state[72]);
TDU2_HOOK(sub_88397640, get_render_state[72]);
TDU2_HOOK(sub_88397510, set_render_state[73]);
TDU2_HOOK(sub_88397650, get_render_state[73]);
TDU2_HOOK(sub_88397538, set_render_state[74]);
TDU2_HOOK(sub_88397660, get_render_state[74]);
TDU2_HOOK(sub_88397560, set_render_state[75]);
TDU2_HOOK(sub_88397670, get_render_state[75]);
TDU2_HOOK(sub_88397680, set_render_state[76]);
TDU2_HOOK(sub_883976C0, get_render_state[76]);
TDU2_HOOK(sub_883977E8, set_render_state[77]);
TDU2_HOOK(sub_88397878, get_render_state[77]);
TDU2_HOOK(sub_88397880, set_render_state[78]);
TDU2_HOOK(sub_88397910, get_render_state[78]);
TDU2_HOOK(sub_88397918, set_render_state[79]);
TDU2_HOOK(sub_883979A8, get_render_state[79]);
TDU2_HOOK(sub_883979B0, set_render_state[80]);
TDU2_HOOK(sub_88397A40, get_render_state[80]);
TDU2_HOOK(sub_88397AF0, set_render_state[81]);
TDU2_HOOK(sub_88397B18, get_render_state[81]);
TDU2_HOOK(sub_88397B28, set_render_state[82]);
TDU2_HOOK(sub_88397B48, get_render_state[82]);
TDU2_HOOK(sub_88397B58, set_render_state[83]);
TDU2_HOOK(sub_88397B78, get_render_state[83]);
TDU2_HOOK(sub_88397B80, set_render_state[84]);
TDU2_HOOK(sub_88397BA0, get_render_state[84]);
TDU2_HOOK(sub_88397BB0, set_render_state[85]);
TDU2_HOOK(sub_88397BD0, get_render_state[85]);
TDU2_HOOK(sub_88397BD8, set_render_state[86]);
TDU2_HOOK(sub_88397C00, get_render_state[86]);
TDU2_HOOK(sub_88397C08, set_render_state[87]);
TDU2_HOOK(sub_88397C30, get_render_state[87]);
TDU2_HOOK(sub_88397C38, set_render_state[88]);
TDU2_HOOK(sub_88397C58, get_render_state[88]);
TDU2_HOOK(sub_88397C60, set_render_state[89]);
TDU2_HOOK(sub_88397C88, get_render_state[89]);
TDU2_HOOK(sub_88397D28, set_render_state[90]);
TDU2_HOOK(sub_88397D48, get_render_state[90]);
TDU2_HOOK(sub_88397D58, set_render_state[91]);
TDU2_HOOK(sub_88397D78, get_render_state[91]);
TDU2_HOOK(sub_88397D88, set_render_state[92]);
TDU2_HOOK(sub_88397DA8, get_render_state[92]);
TDU2_HOOK(sub_88397DB8, set_render_state[93]);
TDU2_HOOK(sub_88397DD0, get_render_state[93]);
TDU2_HOOK(sub_88397DD8, set_render_state[94]);
TDU2_HOOK(sub_88397DE0, get_render_state[94]);
TDU2_HOOK(sub_88397DE8, set_render_state[95]);
TDU2_HOOK(sub_88397DF8, get_render_state[95]);
TDU2_HOOK(sub_88397C90, set_render_state[96]);
TDU2_HOOK(sub_88397CB0, get_render_state[96]);
TDU2_HOOK(sub_88397CC0, set_render_state[97]);
TDU2_HOOK(sub_88397D18, get_render_state[97]);
TDU2_HOOK(sub_88396A10, set_render_state[98]);
TDU2_HOOK(sub_88396A38, get_render_state[98]);
TDU2_HOOK(sub_88396A48, set_render_state[99]);
TDU2_HOOK(sub_88396A88, get_render_state[99]);
TDU2_HOOK(sub_88396AB8, set_render_state[100]);
TDU2_HOOK(sub_88396AD8, get_render_state[100]);

// Sampler state getters & setters (0x8901E7B8, [0..19])
TDU2_HOOK(sub_883B0FA8, set_sampler_state[0]);
TDU2_HOOK(sub_88398588, get_sampler_state[0]);
TDU2_HOOK(sub_883B0FE0, set_sampler_state[1]);
TDU2_HOOK(sub_883985A0, get_sampler_state[1]);
TDU2_HOOK(sub_883B1018, set_sampler_state[2]);
TDU2_HOOK(sub_883985B8, get_sampler_state[2]);
TDU2_HOOK(sub_88398518, set_sampler_state[3]);
TDU2_HOOK(sub_88398560, get_sampler_state[3]);
TDU2_HOOK(sub_88397FB0, set_sampler_state[4]);
TDU2_HOOK(sub_88398078, get_sampler_state[4]);
TDU2_HOOK(sub_88397E08, set_sampler_state[5]);
TDU2_HOOK(sub_88397ED0, get_sampler_state[5]);
TDU2_HOOK(sub_88398150, set_sampler_state[6]);
TDU2_HOOK(sub_88398190, get_sampler_state[6]);
TDU2_HOOK(sub_88398370, set_sampler_state[7]);
TDU2_HOOK(sub_883983D0, get_sampler_state[7]);
TDU2_HOOK(sub_88398418, set_sampler_state[8]);
TDU2_HOOK(sub_88398488, get_sampler_state[8]);
TDU2_HOOK(sub_88398250, set_sampler_state[9]);
TDU2_HOOK(sub_883982B8, get_sampler_state[9]);
TDU2_HOOK(sub_883980B0, set_sampler_state[10]);
TDU2_HOOK(sub_88398140, get_sampler_state[10]);
TDU2_HOOK(sub_88397F08, set_sampler_state[11]);
TDU2_HOOK(sub_88397FA0, get_sampler_state[11]);
TDU2_HOOK(sub_883981A8, set_sampler_state[12]);
TDU2_HOOK(sub_88398240, get_sampler_state[12]);
TDU2_HOOK(sub_88398498, set_sampler_state[13]);
TDU2_HOOK(sub_88398508, get_sampler_state[13]);
TDU2_HOOK(sub_883985D0, set_sampler_state[14]);
TDU2_HOOK(sub_88398610, get_sampler_state[14]);
TDU2_HOOK(sub_883982C8, set_sampler_state[15]);
TDU2_HOOK(sub_88398328, get_sampler_state[15]);
TDU2_HOOK(sub_88398628, set_sampler_state[16]);
TDU2_HOOK(sub_88398668, get_sampler_state[16]);
TDU2_HOOK(sub_88398680, set_sampler_state[17]);
TDU2_HOOK(sub_883986C0, get_sampler_state[17]);
TDU2_HOOK(sub_883986D8, set_sampler_state[18]);
TDU2_HOOK(sub_88398718, get_sampler_state[18]);
TDU2_HOOK(sub_88398730, set_sampler_state[19]);
TDU2_HOOK(sub_88398778, get_sampler_state[19]);
