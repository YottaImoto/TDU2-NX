// Auto-generated TDU2 Mandatory 04 D3D9LTCG 2.0.11626.0 hook bindings for renut_TestDrive2_DLL.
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

REX_EXTERN(__imp__sub_88F456A0);

#if !defined(_WIN32)
// On Switch, shader probing is disabled; generated code for sub_883A8D58/sub_883A88F0 references this symbol.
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
    set_free(&__imp__sub_88F456A0);
  }
  auto fn = reinterpret_cast<GetFn>(GetProcAddress(exe, "RenutTdu2_GetHookTable"));
  const auto* t = fn ? fn() : nullptr;
#else
  RenutTdu2_SetXMemFree(&__imp__sub_88F456A0);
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

// Core D3D9LTCG 2.0.11626.0 hooks (Mandatory 04)
TDU2_HOOK(sub_8839CF28, direct3d_create_device);
TDU2_HOOK(sub_883BADC0, device_swap);
TDU2_HOOK(sub_883BB468, device_present);
TDU2_HOOK(sub_883A6550, device_set_gamma_ramp);
TDU2_HOOK(sub_883A6638, device_set_pwl_gamma);
TDU2_HOOK(sub_8839D270, device_set_screen_extent_query_mode);
TDU2_HOOK(sub_883B81C8, device_block_until_idle);
TDU2_HOOK(sub_883BDC30, device_init_api_state);
TDU2_HOOK(sub_883BDEA0, device_init_pp);
TDU2_HOOK(sub_883BE3F0, device_xenon_init);
TDU2_HOOK(sub_883B78B0, device_kick_off);
TDU2_HOOK(sub_883B7CF8, device_block_on_fence);
TDU2_HOOK(sub_883B8290, device_is_fence_pending);
TDU2_HOOK(sub_8839CB70, blocker_check);
TDU2_HOOK(sub_883A0038, create_texture);
TDU2_HOOK(sub_883A0158, create_surface);
TDU2_HOOK(sub_8839FC50, get_surface_level);
TDU2_HOOK(sub_883A13A8, create_vertex_buffer);
TDU2_HOOK(sub_883A16A0, create_index_buffer);
TDU2_HOOK(sub_883A11B8, resource_add_ref);
TDU2_HOOK(sub_883A1230, resource_release);
TDU2_HOOK(sub_883A0BA8, lock_resource);
TDU2_HOOK(sub_883A0EE0, unlock_resource);
TDU2_HOOK(sub_883A88F0, create_pixel_shader);
TDU2_HOOK(sub_883A8D58, create_vertex_shader);
TDU2_HOOK(sub_883A9270, create_vertex_decl);
TDU2_HOOK(sub_883A8A28, set_pixel_shader);
TDU2_HOOK(sub_883A8E90, set_vertex_shader);
TDU2_HOOK(sub_883A90F0, set_vertex_decl);
TDU2_HOOK(sub_883B42B8, begin_vertices);
TDU2_HOOK(sub_883B4750, end_vertices);
TDU2_HOOK(sub_883B4760, draw_vertices_up);
TDU2_HOOK(sub_883B4D60, draw_vertices);
TDU2_HOOK(sub_883B5150, draw_indexed_vertices);
TDU2_HOOK(sub_883BD8E0, clear);
TDU2_HOOK(sub_883BD9A0, clear_f);
TDU2_HOOK(sub_883B94B8, resolve);
TDU2_HOOK(sub_883BB940, begin_tiling);
TDU2_HOOK(sub_883BBCA8, end_tiling);
TDU2_HOOK(sub_883A0428, set_texture);
TDU2_HOOK(sub_883A55B8, set_stream_source);
TDU2_HOOK(sub_883A5760, set_indices);
TDU2_HOOK(sub_883A5830, set_render_target);
TDU2_HOOK(sub_883A5B80, set_depth_stencil);
TDU2_HOOK(sub_883A5E58, set_surfaces);
TDU2_HOOK(sub_883A54B0, set_viewport);
TDU2_HOOK(sub_883A2CA8, set_viewport_f);
TDU2_HOOK(sub_883A5390, set_scissor_rect);
TDU2_HOOK(sub_883BB7D0, set_predication);
TDU2_HOOK(sub_883A85F8, set_vs_const_b);
TDU2_HOOK(sub_883A8650, set_ps_const_b);
TDU2_HOOK(sub_883A84B8, set_vs_const_i);
TDU2_HOOK(sub_883A8518, set_ps_const_i);
TDU2_HOOK(sub_883A96A8, set_gpr_alloc);

// Render state getters & setters (0x8905E388, [10..100])
TDU2_HOOK(sub_883A36B0, set_render_state[10]);
TDU2_HOOK(sub_883A36E8, get_render_state[10]);
TDU2_HOOK(sub_883A3720, set_render_state[11]);
TDU2_HOOK(sub_883A3748, get_render_state[11]);
TDU2_HOOK(sub_883A36F0, set_render_state[12]);
TDU2_HOOK(sub_883A3710, get_render_state[12]);
TDU2_HOOK(sub_883A2F30, set_render_state[13]);
TDU2_HOOK(sub_883A2F50, get_render_state[13]);
TDU2_HOOK(sub_883A2F00, set_render_state[14]);
TDU2_HOOK(sub_883A2F20, get_render_state[14]);
TDU2_HOOK(sub_883A3010, set_render_state[15]);
TDU2_HOOK(sub_883A3090, get_render_state[15]);
TDU2_HOOK(sub_883A33A0, set_render_state[16]);
TDU2_HOOK(sub_883A3428, get_render_state[16]);
TDU2_HOOK(sub_883A34D0, set_render_state[17]);
TDU2_HOOK(sub_883A3560, get_render_state[17]);
TDU2_HOOK(sub_883A3130, set_render_state[18]);
TDU2_HOOK(sub_883A31B0, get_render_state[18]);
TDU2_HOOK(sub_883A31C0, set_render_state[19]);
TDU2_HOOK(sub_883A3240, get_render_state[19]);
TDU2_HOOK(sub_883A30A0, set_render_state[20]);
TDU2_HOOK(sub_883A3120, get_render_state[20]);
TDU2_HOOK(sub_883A32C0, set_render_state[21]);
TDU2_HOOK(sub_883A3320, get_render_state[21]);
TDU2_HOOK(sub_883A3330, set_render_state[22]);
TDU2_HOOK(sub_883A3390, get_render_state[22]);
TDU2_HOOK(sub_883A3250, set_render_state[23]);
TDU2_HOOK(sub_883A32B0, get_render_state[23]);
TDU2_HOOK(sub_883A2F60, set_render_state[24]);
TDU2_HOOK(sub_883A2F88, get_render_state[24]);
TDU2_HOOK(sub_883A3438, set_render_state[25]);
TDU2_HOOK(sub_883A3470, get_render_state[25]);
TDU2_HOOK(sub_883A34A0, set_render_state[26]);
TDU2_HOOK(sub_883A34C0, get_render_state[26]);
TDU2_HOOK(sub_883A3758, set_render_state[27]);
TDU2_HOOK(sub_883A3790, get_render_state[27]);
TDU2_HOOK(sub_883A3798, set_render_state[28]);
TDU2_HOOK(sub_883A37C0, get_render_state[28]);
TDU2_HOOK(sub_883A3800, set_render_state[29]);
TDU2_HOOK(sub_883A3828, get_render_state[29]);
TDU2_HOOK(sub_883A3838, set_render_state[30]);
TDU2_HOOK(sub_883A3860, get_render_state[30]);
TDU2_HOOK(sub_883A3870, set_render_state[31]);
TDU2_HOOK(sub_883A3890, get_render_state[31]);
TDU2_HOOK(sub_883A37D0, set_render_state[32]);
TDU2_HOOK(sub_883A37F0, get_render_state[32]);
TDU2_HOOK(sub_883A3970, set_render_state[33]);
TDU2_HOOK(sub_883A3988, get_render_state[33]);
TDU2_HOOK(sub_883A3990, set_render_state[34]);
TDU2_HOOK(sub_883A39A8, get_render_state[34]);
TDU2_HOOK(sub_883A39B0, set_render_state[35]);
TDU2_HOOK(sub_883A39C8, get_render_state[35]);
TDU2_HOOK(sub_883A38D0, set_render_state[36]);
TDU2_HOOK(sub_883A38F8, get_render_state[36]);
TDU2_HOOK(sub_883A3908, set_render_state[37]);
TDU2_HOOK(sub_883A3930, get_render_state[37]);
TDU2_HOOK(sub_883A3940, set_render_state[38]);
TDU2_HOOK(sub_883A3960, get_render_state[38]);
TDU2_HOOK(sub_883A38A0, set_render_state[39]);
TDU2_HOOK(sub_883A38C0, get_render_state[39]);
TDU2_HOOK(sub_883A39D0, set_render_state[40]);
TDU2_HOOK(sub_883A39E8, get_render_state[40]);
TDU2_HOOK(sub_883A39F0, set_render_state[41]);
TDU2_HOOK(sub_883A3A08, get_render_state[41]);
TDU2_HOOK(sub_883A3A10, set_render_state[42]);
TDU2_HOOK(sub_883A3A28, get_render_state[42]);
TDU2_HOOK(sub_883A3A30, set_render_state[43]);
TDU2_HOOK(sub_883A3A78, get_render_state[43]);
TDU2_HOOK(sub_883A3D70, set_render_state[44]);
TDU2_HOOK(sub_883A3DB8, get_render_state[44]);
TDU2_HOOK(sub_883A3DC8, set_render_state[45]);
TDU2_HOOK(sub_883A3E08, get_render_state[45]);
TDU2_HOOK(sub_883A3D60, set_render_state[46]);
TDU2_HOOK(sub_883A3D68, get_render_state[46]);
TDU2_HOOK(sub_883A3E18, set_render_state[47]);
TDU2_HOOK(sub_883A3E58, get_render_state[47]);
TDU2_HOOK(sub_883A3C10, set_render_state[48]);
TDU2_HOOK(sub_883A3C30, get_render_state[48]);
TDU2_HOOK(sub_883A3C40, set_render_state[49]);
TDU2_HOOK(sub_883A3C58, get_render_state[49]);
TDU2_HOOK(sub_883A3A88, set_render_state[50]);
TDU2_HOOK(sub_883A3A98, get_render_state[50]);
TDU2_HOOK(sub_883A3AA0, set_render_state[51]);
TDU2_HOOK(sub_883A3B48, get_render_state[51]);
TDU2_HOOK(sub_883A3B68, set_render_state[52]);
TDU2_HOOK(sub_883A3C00, get_render_state[52]);
TDU2_HOOK(sub_883A3C60, set_render_state[53]);
TDU2_HOOK(sub_883A3C98, get_render_state[53]);
TDU2_HOOK(sub_883A3CA0, set_render_state[54]);
TDU2_HOOK(sub_883A3CD8, get_render_state[54]);
TDU2_HOOK(sub_883A3CE0, set_render_state[55]);
TDU2_HOOK(sub_883A3D18, get_render_state[55]);
TDU2_HOOK(sub_883A3D20, set_render_state[56]);
TDU2_HOOK(sub_883A3D58, get_render_state[56]);
TDU2_HOOK(sub_883A4680, set_render_state[57]);
TDU2_HOOK(sub_883A46A8, get_render_state[57]);
TDU2_HOOK(sub_883A4610, set_render_state[58]);
TDU2_HOOK(sub_883A4638, get_render_state[58]);
TDU2_HOOK(sub_883A4648, set_render_state[59]);
TDU2_HOOK(sub_883A4670, get_render_state[59]);
TDU2_HOOK(sub_883A3EE8, set_render_state[60]);
TDU2_HOOK(sub_883A4148, get_render_state[60]);
TDU2_HOOK(sub_883A3F08, set_render_state[61]);
TDU2_HOOK(sub_883A4158, get_render_state[61]);
TDU2_HOOK(sub_883A3F30, set_render_state[62]);
TDU2_HOOK(sub_883A4168, get_render_state[62]);
TDU2_HOOK(sub_883A3F58, set_render_state[63]);
TDU2_HOOK(sub_883A4178, get_render_state[63]);
TDU2_HOOK(sub_883A3F80, set_render_state[64]);
TDU2_HOOK(sub_883A4188, get_render_state[64]);
TDU2_HOOK(sub_883A3FA8, set_render_state[65]);
TDU2_HOOK(sub_883A4198, get_render_state[65]);
TDU2_HOOK(sub_883A3FD0, set_render_state[66]);
TDU2_HOOK(sub_883A41A8, get_render_state[66]);
TDU2_HOOK(sub_883A3FF8, set_render_state[67]);
TDU2_HOOK(sub_883A41B8, get_render_state[67]);
TDU2_HOOK(sub_883A4018, set_render_state[68]);
TDU2_HOOK(sub_883A41C8, get_render_state[68]);
TDU2_HOOK(sub_883A4038, set_render_state[69]);
TDU2_HOOK(sub_883A41D8, get_render_state[69]);
TDU2_HOOK(sub_883A4060, set_render_state[70]);
TDU2_HOOK(sub_883A41E8, get_render_state[70]);
TDU2_HOOK(sub_883A4088, set_render_state[71]);
TDU2_HOOK(sub_883A41F8, get_render_state[71]);
TDU2_HOOK(sub_883A40B0, set_render_state[72]);
TDU2_HOOK(sub_883A4208, get_render_state[72]);
TDU2_HOOK(sub_883A40D8, set_render_state[73]);
TDU2_HOOK(sub_883A4218, get_render_state[73]);
TDU2_HOOK(sub_883A4100, set_render_state[74]);
TDU2_HOOK(sub_883A4228, get_render_state[74]);
TDU2_HOOK(sub_883A4128, set_render_state[75]);
TDU2_HOOK(sub_883A4238, get_render_state[75]);
TDU2_HOOK(sub_883A4248, set_render_state[76]);
TDU2_HOOK(sub_883A4288, get_render_state[76]);
TDU2_HOOK(sub_883A43B0, set_render_state[77]);
TDU2_HOOK(sub_883A4440, get_render_state[77]);
TDU2_HOOK(sub_883A4448, set_render_state[78]);
TDU2_HOOK(sub_883A44D8, get_render_state[78]);
TDU2_HOOK(sub_883A44E0, set_render_state[79]);
TDU2_HOOK(sub_883A4570, get_render_state[79]);
TDU2_HOOK(sub_883A4578, set_render_state[80]);
TDU2_HOOK(sub_883A4608, get_render_state[80]);
TDU2_HOOK(sub_883A46B8, set_render_state[81]);
TDU2_HOOK(sub_883A46E0, get_render_state[81]);
TDU2_HOOK(sub_883A46F0, set_render_state[82]);
TDU2_HOOK(sub_883A4710, get_render_state[82]);
TDU2_HOOK(sub_883A4720, set_render_state[83]);
TDU2_HOOK(sub_883A4740, get_render_state[83]);
TDU2_HOOK(sub_883A4748, set_render_state[84]);
TDU2_HOOK(sub_883A4768, get_render_state[84]);
TDU2_HOOK(sub_883A4778, set_render_state[85]);
TDU2_HOOK(sub_883A4798, get_render_state[85]);
TDU2_HOOK(sub_883A47A0, set_render_state[86]);
TDU2_HOOK(sub_883A47C8, get_render_state[86]);
TDU2_HOOK(sub_883A47D0, set_render_state[87]);
TDU2_HOOK(sub_883A47F8, get_render_state[87]);
TDU2_HOOK(sub_883A4800, set_render_state[88]);
TDU2_HOOK(sub_883A4820, get_render_state[88]);
TDU2_HOOK(sub_883A4828, set_render_state[89]);
TDU2_HOOK(sub_883A4850, get_render_state[89]);
TDU2_HOOK(sub_883A48F0, set_render_state[90]);
TDU2_HOOK(sub_883A4910, get_render_state[90]);
TDU2_HOOK(sub_883A4920, set_render_state[91]);
TDU2_HOOK(sub_883A4940, get_render_state[91]);
TDU2_HOOK(sub_883A4950, set_render_state[92]);
TDU2_HOOK(sub_883A4970, get_render_state[92]);
TDU2_HOOK(sub_883A4980, set_render_state[93]);
TDU2_HOOK(sub_883A4998, get_render_state[93]);
TDU2_HOOK(sub_883A49A0, set_render_state[94]);
TDU2_HOOK(sub_883A49A8, get_render_state[94]);
TDU2_HOOK(sub_883A49B0, set_render_state[95]);
TDU2_HOOK(sub_883A49C0, get_render_state[95]);
TDU2_HOOK(sub_883A4858, set_render_state[96]);
TDU2_HOOK(sub_883A4878, get_render_state[96]);
TDU2_HOOK(sub_883A4888, set_render_state[97]);
TDU2_HOOK(sub_883A48E0, get_render_state[97]);
TDU2_HOOK(sub_883A35D8, set_render_state[98]);
TDU2_HOOK(sub_883A3600, get_render_state[98]);
TDU2_HOOK(sub_883A3610, set_render_state[99]);
TDU2_HOOK(sub_883A3650, get_render_state[99]);
TDU2_HOOK(sub_883A3680, set_render_state[100]);
TDU2_HOOK(sub_883A36A0, get_render_state[100]);

// Sampler state getters & setters (0x8905E848, [0..19])
TDU2_HOOK(sub_883A5150, set_sampler_state[0]);
TDU2_HOOK(sub_883A5188, get_sampler_state[0]);
TDU2_HOOK(sub_883BDB30, set_sampler_state[1]);
TDU2_HOOK(sub_883A51A0, get_sampler_state[1]);
TDU2_HOOK(sub_883BDB68, set_sampler_state[2]);
TDU2_HOOK(sub_883A51B8, get_sampler_state[2]);
TDU2_HOOK(sub_883A50E0, set_sampler_state[3]);
TDU2_HOOK(sub_883A5128, get_sampler_state[3]);
TDU2_HOOK(sub_883A4B78, set_sampler_state[4]);
TDU2_HOOK(sub_883A4C40, get_sampler_state[4]);
TDU2_HOOK(sub_883A49D0, set_sampler_state[5]);
TDU2_HOOK(sub_883A4A98, get_sampler_state[5]);
TDU2_HOOK(sub_883A4D18, set_sampler_state[6]);
TDU2_HOOK(sub_883A4D58, get_sampler_state[6]);
TDU2_HOOK(sub_883A4F38, set_sampler_state[7]);
TDU2_HOOK(sub_883A4F98, get_sampler_state[7]);
TDU2_HOOK(sub_883A4FE0, set_sampler_state[8]);
TDU2_HOOK(sub_883A5050, get_sampler_state[8]);
TDU2_HOOK(sub_883A4E18, set_sampler_state[9]);
TDU2_HOOK(sub_883A4E80, get_sampler_state[9]);
TDU2_HOOK(sub_883A4C78, set_sampler_state[10]);
TDU2_HOOK(sub_883A4D08, get_sampler_state[10]);
TDU2_HOOK(sub_883A4AD0, set_sampler_state[11]);
TDU2_HOOK(sub_883A4B68, get_sampler_state[11]);
TDU2_HOOK(sub_883A4D70, set_sampler_state[12]);
TDU2_HOOK(sub_883A4E08, get_sampler_state[12]);
TDU2_HOOK(sub_883A5060, set_sampler_state[13]);
TDU2_HOOK(sub_883A50D0, get_sampler_state[13]);
TDU2_HOOK(sub_883A51D0, set_sampler_state[14]);
TDU2_HOOK(sub_883A5210, get_sampler_state[14]);
TDU2_HOOK(sub_883A4E90, set_sampler_state[15]);
TDU2_HOOK(sub_883A4EF0, get_sampler_state[15]);
TDU2_HOOK(sub_883A5228, set_sampler_state[16]);
TDU2_HOOK(sub_883A5268, get_sampler_state[16]);
TDU2_HOOK(sub_883A5280, set_sampler_state[17]);
TDU2_HOOK(sub_883A52C0, get_sampler_state[17]);
TDU2_HOOK(sub_883A52D8, set_sampler_state[18]);
TDU2_HOOK(sub_883A5318, get_sampler_state[18]);
TDU2_HOOK(sub_883A5330, set_sampler_state[19]);
TDU2_HOOK(sub_883A5378, get_sampler_state[19]);
