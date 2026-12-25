#pragma once

#include <cstdint>

struct PPCContext;

namespace tdu2::renut_bridge {

using GuestFn = void (*)(PPCContext&, uint8_t*);

// Hook dispatch table populated by banjo_renut_gpu (in renut.exe on PC, or linked statically on Switch)
// and consumed by renut_TestDrive2_DLL (where TestDrive2_DLL.xex's sub_88xxxxxx functions live).
struct HookTable {
  uint32_t version = 1;
  bool (*is_active)() = nullptr;

  // Device / lifecycle
  GuestFn direct3d_create_device = nullptr;  // sub_883903C0 (LTCG: r3=type, r4=flags, r5=pPP, r6=ppDev)
  GuestFn device_swap = nullptr;             // sub_883AE250
  GuestFn device_present = nullptr;          // sub_883AE8F8
  GuestFn device_set_gamma_ramp = nullptr;   // sub_88399950 (LTCG: flags dropped, r3=dev, r4=ramp)
  GuestFn device_set_pwl_gamma = nullptr;    // sub_88399A38 (LTCG: flags dropped, r3=dev, r4=pwl)
  GuestFn device_set_screen_extent_query_mode = nullptr;  // sub_88390708
  GuestFn device_block_until_idle = nullptr; // sub_883AB590
  GuestFn device_init_api_state = nullptr;   // sub_883B1090
  GuestFn device_init_pp = nullptr;          // sub_883B1300
  GuestFn device_xenon_init = nullptr;       // sub_883B1850
  GuestFn device_kick_off = nullptr;         // sub_883AACE0
  GuestFn device_block_on_fence = nullptr;   // sub_883AB0C0
  GuestFn device_is_fence_pending = nullptr; // sub_883AB6F8
  GuestFn blocker_check = nullptr;           // sub_88390008

  // Resources
  GuestFn create_texture = nullptr;          // sub_883934D8 (LTCG: pool dropped, type=r9)
  GuestFn create_surface = nullptr;          // sub_883935F8
  GuestFn get_surface_level = nullptr;       // sub_883930E8 (LTCG: level=0)
  GuestFn create_vertex_buffer = nullptr;    // sub_883947F0 (LTCG: pool dropped)
  GuestFn create_index_buffer = nullptr;     // sub_88394AD8
  GuestFn resource_add_ref = nullptr;        // sub_88394600
  GuestFn resource_release = nullptr;        // sub_88394678
  GuestFn lock_resource = nullptr;           // sub_88393FF0
  GuestFn unlock_resource = nullptr;         // sub_88394328

  // Shaders / declarations
  GuestFn create_pixel_shader = nullptr;     // sub_8839BD90
  GuestFn create_vertex_shader = nullptr;    // sub_8839C1F8
  GuestFn create_vertex_decl = nullptr;      // sub_8839C710
  GuestFn set_pixel_shader = nullptr;        // sub_8839BEC8
  GuestFn set_vertex_shader = nullptr;       // sub_8839C330
  GuestFn set_vertex_decl = nullptr;         // sub_8839C590

  // Draws / clears / tiling / resolve
  GuestFn begin_vertices = nullptr;          // sub_883A76E8
  GuestFn end_vertices = nullptr;            // sub_883A7B80
  GuestFn draw_vertices_up = nullptr;        // sub_883A7B90
  GuestFn draw_vertices = nullptr;           // sub_883A8190
  GuestFn draw_indexed_vertices = nullptr;   // sub_883A8580
  GuestFn clear = nullptr;                   // sub_883B0D98
  GuestFn clear_f = nullptr;                 // sub_883B0E58
  GuestFn resolve = nullptr;                 // sub_883AC948
  GuestFn begin_tiling = nullptr;            // sub_883AEDF8
  GuestFn end_tiling = nullptr;              // sub_883AF160

  // State
  GuestFn set_texture = nullptr;             // sub_883938C8
  GuestFn set_stream_source = nullptr;       // sub_883989B8
  GuestFn set_indices = nullptr;             // sub_88398B60
  GuestFn set_render_target = nullptr;       // sub_88398C30
  GuestFn set_depth_stencil = nullptr;       // sub_88398F80
  GuestFn set_surfaces = nullptr;            // sub_88399258 (SetSurfaces)
  GuestFn set_viewport = nullptr;            // sub_883988B0 (SetViewport)
  GuestFn set_viewport_f = nullptr;          // sub_883960E0 (D3D_SetViewport)
  GuestFn set_scissor_rect = nullptr;        // sub_88398790 (SetScissorRect)
  GuestFn set_predication = nullptr;         // sub_883AEC88 (SetPredication)
  GuestFn set_vs_const_b = nullptr;          // sub_8839BA98
  GuestFn set_ps_const_b = nullptr;          // sub_8839BAF0
  GuestFn set_vs_const_i = nullptr;          // sub_8839B958
  GuestFn set_ps_const_i = nullptr;          // sub_8839B9B8
  GuestFn set_gpr_alloc = nullptr;           // sub_8839CB48
  GuestFn set_render_state[101] = {};
  GuestFn get_render_state[101] = {};
  GuestFn set_sampler_state[20] = {};
  GuestFn get_sampler_state[20] = {};
};

void FillDeviceHooks(HookTable& t);
void FillDrawHooks(HookTable& t);
void FillResourceHooks(HookTable& t);
void FillShaderHooks(HookTable& t);
void FillStateHooks(HookTable& t);

}  // namespace tdu2::renut_bridge

extern "C" {
#if defined(_WIN32)
__declspec(dllexport)
#endif
const tdu2::renut_bridge::HookTable* RenutTdu2_GetHookTable();
#if defined(_WIN32)
__declspec(dllexport)
#endif
void RenutTdu2_SetXMemFree(tdu2::renut_bridge::GuestFn fn);
}
namespace tdu2::renut_bridge {
void CallGameXMemFree(uint32_t ptr, uint32_t attrs);
}
