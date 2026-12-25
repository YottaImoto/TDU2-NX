#include "tdu2_renut_bridge.h"

#include <atomic>
#include <rex/ppc.h>
#include <rex/system/thread_state.h>

#include "renut_engine/gpu/banjo_renut_select.h"

namespace {
bool Tdu2RenutIsActive() {
  return ::banjo::renut_gpu::Active();
}
std::atomic<tdu2::renut_bridge::GuestFn> g_xmem_free{nullptr};
}  // namespace

namespace tdu2::renut_bridge {
void CallGameXMemFree(uint32_t ptr, uint32_t attrs) {
  auto fn = g_xmem_free.load(std::memory_order_acquire);
  if (!fn || !ptr) return;
  auto* ts = rex::runtime::ThreadState::Get();
  if (!ts || !ts->context() || !ts->memory()) return;
  PPCContext& ctx = *ts->context();
  const uint64_t r3 = ctx.r3.u64, r4 = ctx.r4.u64;
  ctx.r3.u64 = ptr;
  ctx.r4.u64 = attrs;
  fn(ctx, ts->memory()->virtual_membase());
  ctx.r3.u64 = r3;
  ctx.r4.u64 = r4;
}
}  // namespace tdu2::renut_bridge

extern "C" {
#if defined(_WIN32)
__declspec(dllexport)
#endif
void RenutTdu2_SetXMemFree(tdu2::renut_bridge::GuestFn fn) {
  g_xmem_free.store(fn, std::memory_order_release);
}
#if defined(_WIN32)
__declspec(dllexport)
#endif
const tdu2::renut_bridge::HookTable* RenutTdu2_GetHookTable() {
  static tdu2::renut_bridge::HookTable table = [] {
    tdu2::renut_bridge::HookTable t;
    t.is_active = &Tdu2RenutIsActive;
    tdu2::renut_bridge::FillDeviceHooks(t);
    tdu2::renut_bridge::FillDrawHooks(t);
    tdu2::renut_bridge::FillResourceHooks(t);
    tdu2::renut_bridge::FillShaderHooks(t);
    tdu2::renut_bridge::FillStateHooks(t);
    return t;
  }();
  return &table;
}
}
