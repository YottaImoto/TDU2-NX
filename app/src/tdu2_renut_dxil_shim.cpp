#include <cstddef>
#include <cstdint>

// Empty DXIL cache shim for Windows builds where XenosRecomp runs with -DXENOS_RECOMP_DXIL=OFF
// (SPIR-V cache is embedded for Vulkan; add dxil.dll later if D3D12 Renut is needed).
extern const uint8_t g_compressedDxilCache[] = {0};
extern const size_t g_dxilCacheCompressedSize = 0;
extern const size_t g_dxilCacheDecompressedSize = 0;
