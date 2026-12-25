// tdu2-nx: runtime shader container capture probe (modeled on DriverSF-NX/app/probes.cpp).
// Enabled only when env var TDU2_SHADER_DUMP points at an output directory.
// Deduplicates by FNV-1a 64-bit hash and writes <out>/vs_<hash>.bin / ps_<hash>.bin + calls.tsv.

#include <cstdint>
#include <cstdlib>
#include <cstring>
#include <filesystem>
#include <fstream>
#include <mutex>
#include <string>
#include <unordered_set>

namespace {

std::mutex g_lock;
std::unordered_set<uint64_t> g_seen;
uint32_t g_serial = 0;

uint32_t ReadBE32(const uint8_t* p) {
  return (uint32_t(p[0]) << 24) | (uint32_t(p[1]) << 16) | (uint32_t(p[2]) << 8) | uint32_t(p[3]);
}

uint64_t Fnv1a64(const uint8_t* data, size_t len) {
  uint64_t h = 14695981039346656037ULL;
  for (size_t i = 0; i < len; ++i) {
    h ^= data[i];
    h *= 1099511628211ULL;
  }
  return h;
}

}  // namespace

extern "C" void Tdu2ProbeShader(const uint8_t* base, uint32_t guest_addr, bool is_vs) {
  static const char* const kOutDir = std::getenv("TDU2_SHADER_DUMP");
  if (!kOutDir || !kOutDir[0] || guest_addr < 0x10000u || guest_addr > 0xFFFFFFF0u)
    return;
  const uint8_t* p = base + guest_addr;
  const uint32_t magic = ReadBE32(p + 0);
  if ((magic >> 16) != 0x102Au)
    return;
  const uint32_t header_size = ReadBE32(p + 4);
  const uint32_t phys_size = ReadBE32(p + 8);
  if (header_size < 36u || header_size >= 65536u || phys_size == 0u || phys_size >= 1048576u)
    return;
  const uint32_t total = header_size + phys_size;
  if (guest_addr > UINT32_MAX - total)
    return;

  const uint64_t hash = Fnv1a64(p, total);
  std::lock_guard<std::mutex> guard(g_lock);
  if (!g_seen.insert(hash).second)
    return;

  std::error_code ec;
  const std::filesystem::path dir(kOutDir);
  std::filesystem::create_directories(dir, ec);

  char fname[64];
  std::snprintf(fname, sizeof(fname), "%s_%016llx.bin", is_vs ? "vs" : "ps",
                static_cast<unsigned long long>(hash));
  std::ofstream out(dir / fname, std::ios::binary);
  if (out) {
    out.write(reinterpret_cast<const char*>(p), total);
  }
  std::ofstream log(dir / "index.tsv", std::ios::app);
  if (log) {
    log << ++g_serial << '\t' << (is_vs ? "vs" : "ps") << '\t'
        << ((magic & 1u) ? "vs" : "ps") << '\t' << fname << '\t'
        << total << '\t' << std::hex << magic << '\t' << guest_addr << std::dec << '\n';
  }
}
