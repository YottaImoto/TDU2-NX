// tdu2-nx: Windows DLL shim for post_codegen verify counters/callbacks.
// On Windows, renut_TestDrive2_DLL is built as a separate SHARED library whose
// generated PCH references these 12 extern "C" symbols defined in renut.exe.
// On Switch, modules are linked statically into the NRO, so this file is WIN32-only.

#include <cstdio>

extern "C" {

volatile unsigned long long g_rex_r1_checked = 0;
volatile unsigned long long g_rex_flush_flow_checked = 0;
volatile unsigned long long g_rex_ro_checked = 0;
volatile unsigned long long g_rex_stack_fwd_checked = 0;
volatile unsigned long long g_rex_call_fwd_checked = 0;
unsigned char g_rex_indirect_census = 0;

void RexFlushFlowMismatch(int on) noexcept {
  static int s_logged = 0;
  if (s_logged < 16) {
    ++s_logged;
    std::fprintf(stderr, "[tdu2_dll] RexFlushFlowMismatch(on=%d)\n", on);
  }
}

void RexR1Mismatch(unsigned long long expected, unsigned long long got) noexcept {
  static int s_logged = 0;
  if (s_logged < 16) {
    ++s_logged;
    std::fprintf(stderr, "[tdu2_dll] RexR1Mismatch(expected=0x%llX got=0x%llX)\n", expected, got);
  }
}

void RexRoMismatch(unsigned address) noexcept {
  static int s_logged = 0;
  if (s_logged < 16) {
    ++s_logged;
    std::fprintf(stderr, "[tdu2_dll] RexRoMismatch(addr=0x%08X)\n", address);
  }
}

void RexIndirectCensus(unsigned /*function*/, unsigned /*site*/, unsigned /*target*/) noexcept {}

void RexCallFwdMismatch(unsigned address, unsigned long long kept, unsigned long long loaded) noexcept {
  static int s_logged = 0;
  if (s_logged < 16) {
    ++s_logged;
    std::fprintf(stderr, "[tdu2_dll] RexCallFwdMismatch(addr=0x%08X kept=0x%llX loaded=0x%llX)\n", address, kept, loaded);
  }
}

void RexStackFwdMismatch(unsigned address) noexcept {
  static int s_logged = 0;
  if (s_logged < 16) {
    ++s_logged;
    std::fprintf(stderr, "[tdu2_dll] RexStackFwdMismatch(addr=0x%08X)\n", address);
  }
}

}  // extern "C"
