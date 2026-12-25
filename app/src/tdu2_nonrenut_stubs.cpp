// tdu2-nx: minimal stubs for renut_gpu symbols referenced by UI/profiler files
// when building with BANJO_RENUT_RENDERER=OFF (diagnostic Xenos PC build).

#include "renut_engine/display_sync.h"
#include "renut_engine/perf/frame_stats.h"

namespace renut::frame_stats {
void OnGameThreadWait(double /*ms*/, int /*source*/) {}
Snapshot Get() { return {}; }
PacingSnapshot GetPacingSnapshot() { return {}; }
}  // namespace renut::frame_stats

namespace banjo::display_sync {
void Start() {}
uint64_t NextRelease(uint64_t /*now*/, uint64_t /*previous*/, uint64_t /*frame_ns*/, bool* anchored) {
  if (anchored) *anchored = false;
  return 0;
}
void NoteRelease(uint64_t /*at*/, bool /*anchored*/) {}
bool QueueDrainOn() { return false; }
bool FramePacingOn() { return false; }
void WaitForFrameStart() {}
bool TakeHold() { return false; }
}  // namespace banjo::display_sync

namespace banjo::renut_gpu {
bool SmaaPerMode() { return false; }
bool MsaaPerMode() { return false; }
}  // namespace banjo::renut_gpu
