// tdu2-nx: hand-written bit-exact ARM64 NEON / C++ natives for TestDrive2_DLL's hottest guest functions.
// Covers ~19.2% of ALL real-Switch TestDrive2_DLL guest arc activity (4.42B / 23.08B arcs):
//   1. sub_88FA4EB0 (7.833%) - Audio multichannel VMX mix-accumulate (dst += gain * src)
//   2. sub_88FA4BA0 (1.643%) + sub_88342E70 (2.188%) - MS-ADPCM block decoder (3.831%)
//   3. sub_889A2548 (2.165%) - Audio multi-bus VMX sum (dst += src[k])
//   4. sub_889C3148 (1.790%) - Eden RenderStateCache::SetVertexShaderConstantF (NEON 4-float compare+dirty)
//   5. sub_88600BC0 (1.337%) - XDK CRT memcpy
//   6. sub_8839B768 (0.798%) - D3D9 SetVertexShaderConstantF
//   7. sub_889C3060 (0.501%) - Eden RenderStateCache::SetPixelShaderConstantF (NEON 4-float compare+dirty)
//   8. sub_886018F0 (0.430%) - XDK CRT memset
//   9. sub_885FC208 (0.214%) - XDK CRT sin (exact TDU2 rodata polynomial)
//  10. sub_8839B840 (0.170%) - D3D9 SetPixelShaderConstantF
//  11. sub_885FDBC0 (0.069%) - XDK CRT exp (exact TDU2 rodata Pade)
//  12. sub_885FC600 (0.019%) - XDK CRT memmove
//  13. sub_88601048 (0.017%) - XDK CRT small/unaligned memcpy
// Every native returns false to DECLINE any edge case (overlap, unaligned, 4GB wrap) before writing anything,
// falling through to the recompiled original immediately.
#pragma once

#include <cmath>
#include <cstdint>
#include <cstring>

#if defined(__aarch64__)
#include <arm_neon.h>
#endif

// Forward declarations for guest helpers invoked from native sub_881A9A40.
DECLARE_REX_FUNC(sub_881A9808);
DECLARE_REX_FUNC(sub_88FBBAE0);

namespace tdu2::natives {

namespace detail {

struct B16 {
  uint8_t b[16];
};

[[gnu::always_inline]] inline B16 L16(const uint8_t* p) {
  B16 v;
  std::memcpy(v.b, p, 16);
  return v;
}
[[gnu::always_inline]] inline void S16(uint8_t* p, const B16& v) {
  std::memcpy(p, v.b, 16);
}

[[gnu::always_inline]] inline uint32_t PhysOff(uint32_t a) {
#if defined(_WIN32) || (defined(__APPLE__) && defined(__aarch64__))
  return a >= 0xE0000000u ? 0x1000u : 0u;
#else
  (void)a;
  return 0u;
#endif
}

[[gnu::always_inline]] inline uint8_t* Raw(uint8_t* base, uint32_t a) {
  return base + a + PhysOff(a);
}

[[gnu::always_inline]] inline bool Straight(uint32_t a, uint32_t n) {
  if (n == 0) return true;
  if (uint64_t(a) + n > 0x100000000ull) return false;
  return PhysOff(a) == PhysOff(a + n - 1u);
}

[[gnu::always_inline]] inline bool Overlap(uint32_t a, uint32_t an, uint32_t b, uint32_t bn) {
  return uint64_t(a) < uint64_t(b) + bn && uint64_t(b) < uint64_t(a) + an;
}

[[gnu::always_inline]] inline void CardRange(uint8_t* base, uint32_t addr, uint32_t len) {
  if (!len) return;
  const uint32_t first = addr >> 12;
  const uint32_t last = (addr + len - 1u) >> 12;
  if (__builtin_expect(last - first <= 1u, 1)) {
    REX_CARD(addr);
    if (__builtin_expect(last != first, 0)) {
      REX_CARD(addr + len - 1u);
    }
    return;
  }
  rex::memory::MarkStoreCardsAt(base, addr, len);
}

[[gnu::always_inline]] inline uint16_t Ld16(const uint8_t* p) {
  uint16_t v;
  std::memcpy(&v, p, 2);
  return __builtin_bswap16(v);
}
[[gnu::always_inline]] inline uint32_t Ld32(const uint8_t* p) {
  uint32_t v;
  std::memcpy(&v, p, 4);
  return __builtin_bswap32(v);
}
[[gnu::always_inline]] inline uint64_t Ld64(const uint8_t* p) {
  uint64_t v;
  std::memcpy(&v, p, 8);
  return __builtin_bswap64(v);
}
[[gnu::always_inline]] inline void St16(uint8_t* p, uint16_t v) {
  v = __builtin_bswap16(v);
  std::memcpy(p, &v, 2);
}
[[gnu::always_inline]] inline void St32(uint8_t* p, uint32_t v) {
  v = __builtin_bswap32(v);
  std::memcpy(p, &v, 4);
}
[[gnu::always_inline]] inline void St64(uint8_t* p, uint64_t v) {
  v = __builtin_bswap64(v);
  std::memcpy(p, &v, 8);
}
[[gnu::always_inline]] inline double D64(uint64_t b) {
  double d;
  std::memcpy(&d, &b, 8);
  return d;
}
[[gnu::always_inline]] inline uint64_t U64(double d) {
  uint64_t b;
  std::memcpy(&b, &d, 8);
  return b;
}
[[gnu::always_inline]] inline float F32(uint32_t b) {
  float f;
  std::memcpy(&f, &b, 4);
  return f;
}

[[gnu::always_inline]] inline void Fence() { __asm__ __volatile__("" ::: "memory"); }
template <class T>
[[gnu::always_inline]] inline void Pin(T& x) {
#if defined(__aarch64__)
  __asm__ __volatile__("" : "+w"(x));
#elif defined(__x86_64__) || defined(_M_X64)
  __asm__ __volatile__("" : "+x"(x));
#endif
}

// 1 <= n <= 64; all loads before all stores (memmove-safe for any overlap).
[[gnu::always_inline]] inline void CopySmall(uint8_t* d, const uint8_t* s, uint32_t n) {
  if (n >= 16) {
    if (n > 32) {
      const B16 a = L16(s), b = L16(s + 16), c = L16(s + n - 32), e = L16(s + n - 16);
      S16(d, a);
      S16(d + 16, b);
      S16(d + n - 32, c);
      S16(d + n - 16, e);
    } else {
      const B16 a = L16(s), e = L16(s + n - 16);
      S16(d, a);
      S16(d + n - 16, e);
    }
  } else if (n >= 8) {
    uint64_t a, e;
    std::memcpy(&a, s, 8);
    std::memcpy(&e, s + n - 8, 8);
    std::memcpy(d, &a, 8);
    std::memcpy(d + n - 8, &e, 8);
  } else if (n >= 4) {
    uint32_t a, e;
    std::memcpy(&a, s, 4);
    std::memcpy(&e, s + n - 4, 4);
    std::memcpy(d, &a, 4);
    std::memcpy(d + n - 4, &e, 4);
  } else if (n >= 2) {
    uint16_t a, e;
    std::memcpy(&a, s, 2);
    std::memcpy(&e, s + n - 2, 2);
    std::memcpy(d, &a, 2);
    std::memcpy(d + n - 2, &e, 2);
  } else {
    *d = *s;
  }
}

// 64 < n <= 128; all loads before all stores.
[[gnu::always_inline]] inline void CopyMedium(uint8_t* d, const uint8_t* s, uint32_t n) {
  const B16 a = L16(s), b = L16(s + 16), c = L16(s + 32), e = L16(s + 48);
  const B16 f = L16(s + n - 64), g = L16(s + n - 48), h = L16(s + n - 32), i = L16(s + n - 16);
  S16(d, a);
  S16(d + 16, b);
  S16(d + 32, c);
  S16(d + 48, e);
  S16(d + n - 64, f);
  S16(d + n - 48, g);
  S16(d + n - 32, h);
  S16(d + n - 16, i);
}

// 1 <= n <= 64, every byte = v.
[[gnu::always_inline]] inline void FillSmall(uint8_t* d, uint8_t v, uint32_t n) {
  if (n >= 16) {
    B16 x;
    std::memset(x.b, v, 16);
    S16(d, x);
    S16(d + n - 16, x);
    if (n > 32) {
      S16(d + 16, x);
      S16(d + n - 32, x);
    }
  } else {
    const uint64_t x = uint64_t(v) * 0x0101010101010101ull;
    if (n >= 8) {
      std::memcpy(d, &x, 8);
      std::memcpy(d + n - 8, &x, 8);
    } else if (n >= 4) {
      std::memcpy(d, &x, 4);
      std::memcpy(d + n - 4, &x, 4);
    } else if (n >= 2) {
      std::memcpy(d, &x, 2);
      std::memcpy(d + n - 2, &x, 2);
    } else {
      *d = v;
    }
  }
}

[[gnu::always_inline]] inline simde__m128 LoadVecBE(const uint8_t* p) {
  return simde_mm_castsi128_ps(REX_BSWAP128(simde_mm_load_si128(reinterpret_cast<const simde__m128i*>(p))));
}
[[gnu::always_inline]] inline void StoreVecBE(uint8_t* p, simde__m128 v) {
  simde_mm_store_si128(reinterpret_cast<simde__m128i*>(p), REX_BSWAP128(simde_mm_castps_si128(v)));
}

static constexpr int32_t kAdpcmAdapt[16] = {
    230, 230, 230, 230, 307, 409, 512, 614, 768, 614, 512, 409, 307, 230, 230, 230};
static constexpr int32_t kAdpcmNibble[16] = {
    0, 1, 2, 3, 4, 5, 6, 7, -8, -7, -6, -5, -4, -3, -2, -1};

[[gnu::always_inline]] inline int16_t AdpcmStep(uint32_t nib, int32_t c1, int32_t c2,
                                                int32_t& s1, int32_t& s2, int32_t& delta) {
  int32_t pred = (s1 * c1 + s2 * c2) / 256 + kAdpcmNibble[nib] * delta;
  if (pred > 32767) pred = 32767;
  else if (pred < -32768) pred = -32768;
  int32_t nd = (kAdpcmAdapt[nib] * delta) / 256;
  if (nd < 16) nd = 16;
  delta = nd;
  s2 = s1;
  s1 = pred;
  return static_cast<int16_t>(pred);
}

template <uint32_t kFirst, uint32_t kMaskOff>
[[gnu::always_inline]] inline bool D3DConstantsUpload(PPCContext& __restrict ctx, uint8_t* base) {
  if (ctx.r6.u64 >> 32) [[unlikely]] return false;
  const uint32_t count = ctx.r6.u32, src = ctx.r5.u32, mask = ctx.r3.u32 + kMaskOff;
  const uint32_t dst = (((ctx.r4.u32 + kFirst) << 4) + ctx.r3.u32) & ~15u;
  if (mask > 0xFFFFFFF7u) [[unlikely]] return false;
  if (count > 0x0FFFFFFFu) [[unlikely]] return false;
  const uint32_t bytes = count << 4;
  if (count) {
    if (!Straight(dst, bytes) || !Straight(src, bytes)) [[unlikely]] return false;
    if (uint32_t(src - dst) < bytes || uint32_t(dst - src) < bytes) [[unlikely]] return false;
    CardRange(base, dst, bytes);
    uint8_t* d = Raw(base, dst);
    const uint8_t* p = Raw(base, src);
    if (count <= 8) {
      const uint8_t* const end = p + bytes;
      do {
        S16(d, L16(p));
        d += 16;
        p += 16;
      } while (p != end);
    } else {
      std::memcpy(d, p, bytes);
    }
  }
  CardRange(base, mask, 8);
  uint64_t m;
  std::memcpy(&m, Raw(base, mask), 8);
  m |= __builtin_bswap64(ctx.r7.u64);
  std::memcpy(Raw(base, mask), &m, 8);
  return true;
}

// Eden RenderStateCache::Set{Vertex,Pixel}ShaderConstantF (sub_889C3148 / sub_889C3060)
template <uint32_t kDirtyBase, uint32_t kConstBase, uint32_t kMaxOff, uint32_t kMinOff>
[[gnu::always_inline]] inline bool EdenSetConstantsF(PPCContext& __restrict ctx, uint8_t* base) {
  const uint32_t obj = ctx.r3.u32;
  const uint32_t start = ctx.r4.u32;
  const uint32_t src = ctx.r5.u32;
  const uint32_t count = ctx.r6.u32;
  const uint32_t end = start + count;
  if (end >= 256u || start >= end) {
    ctx.r3.u64 = 0;
    return true;
  }
  const uint32_t c_addr = obj + kConstBase + (start << 4);
  const uint32_t c_bytes = count << 4;
  const uint32_t d_addr = obj + kDirtyBase + (start << 2);
  const uint32_t d_bytes = count << 2;
  if (!Straight(obj, kConstBase + 4096u) || !Straight(src, c_bytes)) [[unlikely]] return false;
  if (Overlap(src, c_bytes, obj, kConstBase + 4096u)) [[unlikely]] return false;

  ctx.fpscr.disableFlushMode();
  Fence();

  uint8_t* cp = Raw(base, c_addr);
  uint8_t* dp = Raw(base, d_addr);
  const uint8_t* sp = Raw(base, src);
  uint32_t first_dirty = 0xFFFFFFFFu;
  uint32_t last_dirty = 0;

#if defined(__aarch64__)
  const uint32x4_t exp_mask = vdupq_n_u32(0x7F800000u);
  uint32x4_t any_exp_ff = vdupq_n_u32(0u);
  for (uint32_t i = 0; i < count; ++i) {
    const uint8_t* si = sp + (i << 4);
    uint8_t* ci = cp + (i << 4);
    uint8x16_t raw_c = vld1q_u8(ci);
    uint8x16_t raw_s = vld1q_u8(si);
    float32x4_t fc = vreinterpretq_f32_u8(vrev32q_u8(raw_c));
    float32x4_t fs = vreinterpretq_f32_u8(vrev32q_u8(raw_s));
    uint32x4_t eq = vceqq_f32(fc, fs);
    if (vminvq_u32(eq) == 0xFFFFFFFFu) continue;
    // Defer SNaN exponent reduction out of the hot loop to eliminate per-reg umaxv+fmov stall.
    uint32x4_t su = vreinterpretq_u32_f32(fs);
    any_exp_ff = vorrq_u32(any_exp_ff, vceqq_u32(vandq_u32(su, exp_mask), exp_mask));
    vst1q_u8(ci, raw_s);
    St32(dp + (i << 2), 1u);
    const uint32_t reg = start + i;
    if (first_dirty == 0xFFFFFFFFu) first_dirty = reg;
    last_dirty = reg;
  }
  if (__builtin_expect(vmaxvq_u32(any_exp_ff) != 0u, 0)) {
    const uint32_t first_i = first_dirty - start;
    const uint32_t last_i = last_dirty - start;
    for (uint32_t i = first_i; i <= last_i; ++i) {
      if (Ld32(dp + (i << 2)) == 0u) continue;
      uint8_t* ci = cp + (i << 4);
      for (int k = 0; k < 4; ++k) {
        uint32_t b = Ld32(ci + (k << 2));
        uint32_t qb = rex::ppc::QuietSingleBits(b);
        if (qb != b) St32(ci + (k << 2), qb);
      }
    }
  }
#else
  for (uint32_t i = 0; i < count; ++i) {
    const uint8_t* si = sp + (i << 4);
    uint8_t* ci = cp + (i << 4);
    uint32_t cw[4], sw[4];
    std::memcpy(cw, ci, 16);
    std::memcpy(sw, si, 16);
    bool same = true;
    for (int k = 0; k < 4; ++k) {
      float fc = F32(__builtin_bswap32(cw[k]));
      float fs = F32(__builtin_bswap32(sw[k]));
      if (!(fc == fs)) {
        same = false;
        break;
      }
    }
    if (same) continue;
    for (int k = 0; k < 4; ++k) {
      uint32_t b = rex::ppc::QuietSingleBits(__builtin_bswap32(sw[k]));
      St32(ci + k * 4, b);
    }
    St32(dp + (i << 2), 1u);
    const uint32_t reg = start + i;
    if (first_dirty == 0xFFFFFFFFu) first_dirty = reg;
    last_dirty = reg;
  }
#endif

  if (first_dirty != 0xFFFFFFFFu) {
    const uint32_t touch_off = first_dirty - start;
    const uint32_t touch_cnt = last_dirty - first_dirty + 1u;
    CardRange(base, c_addr + (touch_off << 4), touch_cnt << 4);
    CardRange(base, d_addr + (touch_off << 2), touch_cnt << 2);
    uint8_t* pmax = Raw(base, obj + kMaxOff);
    uint8_t* pmin = Raw(base, obj + kMinOff);
    uint32_t cur_max = Ld32(pmax);
    uint32_t cur_min = Ld32(pmin);
    if (last_dirty > cur_max) St32(pmax, last_dirty);
    if (first_dirty < cur_min) St32(pmin, first_dirty);
    CardRange(base, obj + kMaxOff, 8);
  }
  ctx.r3.u64 = 0;
  return true;
}

}  // namespace detail

// 1. sub_88FA4EB0 (7.833% of ALL TDU2_DLL arcs) - Audio multichannel VMX mix-accumulate:
//    r3 = src_channels, r4 = dst, r5 = num_channels (s32), r6 = num_samples (s32), r7 = gains[r5] (BE f32)
[[gnu::always_inline]] inline bool n_88FA4EB0(PPCContext& __restrict ctx, uint8_t* base) {
  const int32_t nch = ctx.r5.s32;
  if (nch <= 0) return true;
  const int32_t nsamp = ctx.r6.s32;
  const int32_t vecs = nsamp / 4;
  if (vecs <= 0 || nch > 64 || vecs > 65536) [[unlikely]] return false;

  const uint32_t src = ctx.r3.u32;
  const uint32_t dst = ctx.r4.u32;
  const uint32_t gains = ctx.r7.u32;
  const uint32_t stride = uint32_t(nsamp) << 2;
  const uint32_t dst_bytes = uint32_t(vecs) << 4;
  const uint32_t sp_slot = ctx.r1.u32 - 16u;
  if ((src & 15u) || (dst & 15u) || (stride & 15u)) [[unlikely]] return false;
  const uint64_t total_src = uint64_t(uint32_t(nch - 1)) * stride + dst_bytes;
  if (total_src > 0x10000000ull) [[unlikely]] return false;
  const uint32_t src_span = uint32_t(total_src);
  const uint32_t gains_bytes = uint32_t(nch) << 2;
  if (!detail::Straight(dst, dst_bytes) || !detail::Straight(src, src_span) ||
      !detail::Straight(gains, gains_bytes) || !detail::Straight(sp_slot, 16u)) [[unlikely]]
    return false;
  if (detail::Overlap(dst, dst_bytes, src, src_span) ||
      detail::Overlap(dst, dst_bytes, gains, gains_bytes) ||
      detail::Overlap(dst, dst_bytes, sp_slot, 16u) ||
      detail::Overlap(sp_slot, 16u, gains, gains_bytes) ||
      detail::Overlap(sp_slot, 16u, src, src_span)) [[unlikely]]
    return false;

  ctx.fpscr.enableFlushMode();
  detail::Fence();
  detail::CardRange(base, dst, dst_bytes);

  // Load all channel gains once (and mirror the original's last stfs to -16(r1)).
  float g[64];
  const uint8_t* gp = detail::Raw(base, gains);
  uint32_t last_qb = 0;
  for (int32_t c = 0; c < nch; ++c) {
    last_qb = rex::ppc::QuietSingleBits(detail::Ld32(gp + (c << 2)));
    g[c] = detail::F32(last_qb);
  }
  detail::St32(detail::Raw(base, sp_slot), last_qb);

  uint8_t* dp = detail::Raw(base, dst);
  const uint8_t* sp_base = detail::Raw(base, src);
#if defined(__aarch64__)
  // Cortex-A57 has a 32 KB 2-way L1D cache: channel-outer streaming avoids 2-way set-conflict
  // thrashing across power-of-2 channel strides AND uses 1-cycle rev32 (instead of 3-cycle tbl).
  // Accumulation order across channels c = 0..nch-1 is 100% bit-exact with the original.
  for (int32_t c = 0; c < nch; ++c) {
    const float32x4_t vg = vdupq_n_f32(g[c]);
    const uint8_t* s = sp_base + uint64_t(uint32_t(c)) * stride;
    uint8_t* d = dp;
    uint32_t k = 0;
    for (; k + 4u <= uint32_t(vecs); k += 4u) {
      float32x4_t d0 = vreinterpretq_f32_u8(vrev32q_u8(vld1q_u8(d)));
      float32x4_t d1 = vreinterpretq_f32_u8(vrev32q_u8(vld1q_u8(d + 16)));
      float32x4_t d2 = vreinterpretq_f32_u8(vrev32q_u8(vld1q_u8(d + 32)));
      float32x4_t d3 = vreinterpretq_f32_u8(vrev32q_u8(vld1q_u8(d + 48)));
      float32x4_t s0 = vreinterpretq_f32_u8(vrev32q_u8(vld1q_u8(s)));
      float32x4_t s1 = vreinterpretq_f32_u8(vrev32q_u8(vld1q_u8(s + 16)));
      float32x4_t s2 = vreinterpretq_f32_u8(vrev32q_u8(vld1q_u8(s + 32)));
      float32x4_t s3 = vreinterpretq_f32_u8(vrev32q_u8(vld1q_u8(s + 48)));
      d0 = vfmaq_f32(d0, s0, vg);
      d1 = vfmaq_f32(d1, s1, vg);
      d2 = vfmaq_f32(d2, s2, vg);
      d3 = vfmaq_f32(d3, s3, vg);
      vst1q_u8(d, vrev32q_u8(vreinterpretq_u8_f32(d0)));
      vst1q_u8(d + 16, vrev32q_u8(vreinterpretq_u8_f32(d1)));
      vst1q_u8(d + 32, vrev32q_u8(vreinterpretq_u8_f32(d2)));
      vst1q_u8(d + 48, vrev32q_u8(vreinterpretq_u8_f32(d3)));
      d += 64;
      s += 64;
    }
    for (; k < uint32_t(vecs); ++k) {
      float32x4_t d0 = vreinterpretq_f32_u8(vrev32q_u8(vld1q_u8(d)));
      float32x4_t s0 = vreinterpretq_f32_u8(vrev32q_u8(vld1q_u8(s)));
      d0 = vfmaq_f32(d0, s0, vg);
      vst1q_u8(d, vrev32q_u8(vreinterpretq_u8_f32(d0)));
      d += 16;
      s += 16;
    }
  }
#else
  uint32_t k = 0;
  for (; k + 4u <= uint32_t(vecs); k += 4u) {
    uint8_t* d = dp + (k << 4);
    simde__m128 d0 = detail::LoadVecBE(d);
    simde__m128 d1 = detail::LoadVecBE(d + 16);
    simde__m128 d2 = detail::LoadVecBE(d + 32);
    simde__m128 d3 = detail::LoadVecBE(d + 48);
    const uint8_t* s = sp_base + (k << 4);
    for (int32_t c = 0; c < nch; ++c) {
      const simde__m128 vg = simde_mm_set1_ps(g[c]);
      d0 = REX_VMADDFP(detail::LoadVecBE(s), vg, d0);
      d1 = REX_VMADDFP(detail::LoadVecBE(s + 16), vg, d1);
      d2 = REX_VMADDFP(detail::LoadVecBE(s + 32), vg, d2);
      d3 = REX_VMADDFP(detail::LoadVecBE(s + 48), vg, d3);
      s += stride;
    }
    detail::StoreVecBE(d, d0);
    detail::StoreVecBE(d + 16, d1);
    detail::StoreVecBE(d + 32, d2);
    detail::StoreVecBE(d + 48, d3);
  }
  for (; k < uint32_t(vecs); ++k) {
    uint8_t* d = dp + (k << 4);
    simde__m128 d0 = detail::LoadVecBE(d);
    const uint8_t* s = sp_base + (k << 4);
    for (int32_t c = 0; c < nch; ++c) {
      d0 = REX_VMADDFP(detail::LoadVecBE(s), simde_mm_set1_ps(g[c]), d0);
      s += stride;
    }
    detail::StoreVecBE(d, d0);
  }
#endif
  return true;
}

// 2. sub_88FA4BA0 (1.643% + 2.188% from sub_88342E70 = 3.831%) - MS-ADPCM block decoder:
//    r3 = src_block (bytes swapped in-place at +1..+6!), r4 = block_bytes, r5 = dst_pcm, r6 = coeff_table
[[gnu::always_inline]] inline bool n_88FA4BA0(PPCContext& __restrict ctx, uint8_t* base) {
  const uint32_t src = ctx.r3.u32;
  const int32_t blen = ctx.r4.s32;
  const uint32_t dst = ctx.r5.u32;
  const uint32_t coeffs = ctx.r6.u32;
  if (blen < 7 || blen > 65536) [[unlikely]] return false;
  const uint32_t nbytes = uint32_t(blen - 7);
  const uint32_t dst_bytes = 4u + (nbytes << 2);
  if (!detail::Straight(src, uint32_t(blen)) || !detail::Straight(dst, dst_bytes) ||
      !detail::Straight(coeffs, 1024u)) [[unlikely]]
    return false;
  if (detail::Overlap(src, uint32_t(blen), dst, dst_bytes) ||
      detail::Overlap(src, 7u, coeffs, 1024u) ||
      detail::Overlap(dst, dst_bytes, coeffs, 1024u)) [[unlikely]]
    return false;

  uint8_t* sp = detail::Raw(base, src);
  uint8_t* dp = detail::Raw(base, dst);
  const uint8_t* cp = detail::Raw(base, coeffs);

  // Original swaps the 3 LE 16-bit header values to BE in-place at src+1, src+3, src+5.
  const uint16_t raw_delta = uint16_t(sp[1] | (uint16_t(sp[2]) << 8));
  const uint16_t raw_s1 = uint16_t(sp[3] | (uint16_t(sp[4]) << 8));
  const uint16_t raw_s2 = uint16_t(sp[5] | (uint16_t(sp[6]) << 8));
  detail::St16(sp + 1, raw_delta);
  detail::St16(sp + 3, raw_s1);
  detail::St16(sp + 5, raw_s2);
  detail::CardRange(base, src + 1u, 6u);

  int32_t delta = int32_t(int16_t(raw_delta));
  int32_t s1 = int32_t(int16_t(raw_s1));
  int32_t s2 = int32_t(int16_t(raw_s2));

  detail::St16(dp, uint16_t(int16_t(s2)));
  detail::St16(dp + 2, uint16_t(int16_t(s1)));
  detail::CardRange(base, dst, dst_bytes);

  const uint32_t pred_idx = sp[0];
  const int32_t c1 = int32_t(int16_t(detail::Ld16(cp + (pred_idx << 2))));
  const int32_t c2 = int32_t(int16_t(detail::Ld16(cp + (pred_idx << 2) + 2u)));

  uint8_t* out = dp + 4;
  const uint8_t* in = sp + 7;
  for (uint32_t i = 0; i < nbytes; ++i) {
    const uint8_t b = in[i];
    const int16_t o0 = detail::AdpcmStep(b >> 4, c1, c2, s1, s2, delta);
    const int16_t o1 = detail::AdpcmStep(b & 0xFu, c1, c2, s1, s2, delta);
    detail::St16(out, uint16_t(o0));
    detail::St16(out + 2, uint16_t(o1));
    out += 4;
  }
  return true;
}

// 3. sub_88342E70 (standalone MS-ADPCM nibble decoder for any remaining callers)
[[gnu::always_inline]] inline bool n_88342E70(PPCContext& __restrict ctx, uint8_t* base) {
  const uint32_t nib = ctx.r3.u32;
  if (nib >= 16u) [[unlikely]] return false;
  const int32_t c1 = ctx.r4.s32;
  const int32_t c2 = ctx.r5.s32;
  const uint32_t p_s1 = ctx.r6.u32;
  const uint32_t p_s2 = ctx.r7.u32;
  const uint32_t p_delta = ctx.r8.u32;
  if (!detail::Straight(p_s1, 4u) || !detail::Straight(p_s2, 4u) || !detail::Straight(p_delta, 4u)) [[unlikely]]
    return false;
  if (detail::Overlap(p_s1, 4u, p_s2, 4u) || detail::Overlap(p_s1, 4u, p_delta, 4u) ||
      detail::Overlap(p_s2, 4u, p_delta, 4u)) [[unlikely]]
    return false;

  uint8_t* m_s1 = detail::Raw(base, p_s1);
  uint8_t* m_s2 = detail::Raw(base, p_s2);
  uint8_t* m_delta = detail::Raw(base, p_delta);
  int32_t s1 = int32_t(detail::Ld32(m_s1));
  int32_t s2 = int32_t(detail::Ld32(m_s2));
  int32_t delta = int32_t(detail::Ld32(m_delta));
  const int16_t out = detail::AdpcmStep(nib, c1, c2, s1, s2, delta);
  detail::St32(m_delta, uint32_t(delta));
  detail::St32(m_s2, uint32_t(s2));
  detail::St32(m_s1, uint32_t(s1));
  REX_CARD(p_delta);
  REX_CARD(p_s2);
  REX_CARD(p_s1);
  ctx.r3.s64 = int64_t(out);
  return true;
}

// 4. sub_889A2548 (2.165% of ALL TDU2_DLL arcs) - Audio multi-bus VMX sum:
//    r3 = u32* src_ptrs, r4 = num_sources, r5 = dst_base, r6 = num_samples, r7 = num_channels
[[gnu::always_inline]] inline bool n_889A2548(PPCContext& __restrict ctx, uint8_t* base) {
  const uint32_t nch = ctx.r7.u32;
  const uint32_t nsrc = ctx.r4.u32;
  const uint32_t vecs = ctx.r6.u32 >> 2;
  if (nch == 0 || nsrc == 0 || vecs == 0) return true;
  if (nch > 32u || nsrc > 64u || vecs > 65536u) [[unlikely]] return false;

  const uint32_t ptrs_addr = ctx.r3.u32;
  const uint32_t dst_base = ctx.r5.u32;
  const uint32_t stride = ctx.r6.u32 << 2;
  const uint32_t ch_bytes = vecs << 4;
  if ((dst_base & 15u) || (stride & 15u)) [[unlikely]] return false;
  const uint64_t total_dst = uint64_t(nch - 1u) * stride + ch_bytes;
  if (total_dst > 0x10000000ull) [[unlikely]] return false;
  const uint32_t dst_span = uint32_t(total_dst);
  if (!detail::Straight(ptrs_addr, nsrc << 2) || !detail::Straight(dst_base, dst_span)) [[unlikely]] return false;
  if (detail::Overlap(ptrs_addr, nsrc << 2, dst_base, dst_span)) [[unlikely]] return false;

  uint32_t src_addrs[64];
  uint32_t active_nsrc = 0;
  const uint8_t* pp = detail::Raw(base, ptrs_addr);
  for (uint32_t s = 0; s < nsrc; ++s) {
    const uint32_t sa = detail::Ld32(pp + (s << 2));
    if (sa == dst_base) continue;  // original skips src_ch == dst_ch
    if ((sa & 15u) || !detail::Straight(sa, dst_span)) [[unlikely]] return false;
    if (detail::Overlap(sa, dst_span, dst_base, dst_span)) [[unlikely]] return false;
    src_addrs[active_nsrc++] = sa;
  }
  if (active_nsrc == 0) return true;

  ctx.fpscr.enableFlushMode();
  detail::Fence();
  detail::CardRange(base, dst_base, dst_span);

  for (uint32_t ch = 0; ch < nch; ++ch) {
    const uint32_t off = ch * stride;
    uint8_t* dp = detail::Raw(base, dst_base + off);
#if defined(__aarch64__)
    // Stream one source buffer into dst sequentially (1-cycle rev32, zero 2-way L1D conflict misses,
    // zero per-vector stack reloads of src_addrs[s]; exact same accumulation order s = 0..active_nsrc-1).
    for (uint32_t s = 0; s < active_nsrc; ++s) {
      const uint8_t* sp = detail::Raw(base, src_addrs[s] + off);
      uint8_t* d = dp;
      uint32_t k = 0;
      for (; k + 4u <= vecs; k += 4u) {
        float32x4_t d0 = vreinterpretq_f32_u8(vrev32q_u8(vld1q_u8(d)));
        float32x4_t d1 = vreinterpretq_f32_u8(vrev32q_u8(vld1q_u8(d + 16)));
        float32x4_t d2 = vreinterpretq_f32_u8(vrev32q_u8(vld1q_u8(d + 32)));
        float32x4_t d3 = vreinterpretq_f32_u8(vrev32q_u8(vld1q_u8(d + 48)));
        float32x4_t s0 = vreinterpretq_f32_u8(vrev32q_u8(vld1q_u8(sp)));
        float32x4_t s1 = vreinterpretq_f32_u8(vrev32q_u8(vld1q_u8(sp + 16)));
        float32x4_t s2 = vreinterpretq_f32_u8(vrev32q_u8(vld1q_u8(sp + 32)));
        float32x4_t s3 = vreinterpretq_f32_u8(vrev32q_u8(vld1q_u8(sp + 48)));
        d0 = vaddq_f32(d0, s0);
        d1 = vaddq_f32(d1, s1);
        d2 = vaddq_f32(d2, s2);
        d3 = vaddq_f32(d3, s3);
        vst1q_u8(d, vrev32q_u8(vreinterpretq_u8_f32(d0)));
        vst1q_u8(d + 16, vrev32q_u8(vreinterpretq_u8_f32(d1)));
        vst1q_u8(d + 32, vrev32q_u8(vreinterpretq_u8_f32(d2)));
        vst1q_u8(d + 48, vrev32q_u8(vreinterpretq_u8_f32(d3)));
        d += 64;
        sp += 64;
      }
      for (; k < vecs; ++k) {
        float32x4_t d0 = vreinterpretq_f32_u8(vrev32q_u8(vld1q_u8(d)));
        float32x4_t s0 = vreinterpretq_f32_u8(vrev32q_u8(vld1q_u8(sp)));
        d0 = vaddq_f32(d0, s0);
        vst1q_u8(d, vrev32q_u8(vreinterpretq_u8_f32(d0)));
        d += 16;
        sp += 16;
      }
    }
#else
    uint32_t k = 0;
    for (; k + 4u <= vecs; k += 4u) {
      uint8_t* d = dp + (k << 4);
      simde__m128 d0 = detail::LoadVecBE(d);
      simde__m128 d1 = detail::LoadVecBE(d + 16);
      simde__m128 d2 = detail::LoadVecBE(d + 32);
      simde__m128 d3 = detail::LoadVecBE(d + 48);
      for (uint32_t s = 0; s < active_nsrc; ++s) {
        const uint8_t* sp = detail::Raw(base, src_addrs[s] + off) + (k << 4);
        d0 = simde_mm_add_ps(d0, detail::LoadVecBE(sp));
        d1 = simde_mm_add_ps(d1, detail::LoadVecBE(sp + 16));
        d2 = simde_mm_add_ps(d2, detail::LoadVecBE(sp + 32));
        d3 = simde_mm_add_ps(d3, detail::LoadVecBE(sp + 48));
      }
      detail::StoreVecBE(d, d0);
      detail::StoreVecBE(d + 16, d1);
      detail::StoreVecBE(d + 32, d2);
      detail::StoreVecBE(d + 48, d3);
    }
    for (; k < vecs; ++k) {
      uint8_t* d = dp + (k << 4);
      simde__m128 d0 = detail::LoadVecBE(d);
      for (uint32_t s = 0; s < active_nsrc; ++s) {
        const uint8_t* sp = detail::Raw(base, src_addrs[s] + off) + (k << 4);
        d0 = simde_mm_add_ps(d0, detail::LoadVecBE(sp));
      }
      detail::StoreVecBE(d, d0);
    }
#endif
  }
  return true;
}

// 5 & 6. Eden RenderStateCache::SetVertexShaderConstantF (1.790%) & SetPixelShaderConstantF (0.501%)
[[gnu::always_inline]] inline bool n_889C3148(PPCContext& __restrict ctx, uint8_t* base) {
  return detail::EdenSetConstantsF<460u, 2544u, 2516u, 2520u>(ctx, base);
}
[[gnu::always_inline]] inline bool n_889C3060(PPCContext& __restrict ctx, uint8_t* base) {
  return detail::EdenSetConstantsF<1488u, 6640u, 2524u, 2528u>(ctx, base);
}

// 7 & 8. D3D9 SetVertexShaderConstantF (0.798%) & SetPixelShaderConstantF (0.170%)
[[gnu::always_inline]] inline bool n_8839B768(PPCContext& __restrict ctx, uint8_t* base) {
  return detail::D3DConstantsUpload<120u, 0u>(ctx, base);
}
[[gnu::always_inline]] inline bool n_8839B840(PPCContext& __restrict ctx, uint8_t* base) {
  return detail::D3DConstantsUpload<376u, 8u>(ctx, base);
}

// 9. sub_88600BC0 (1.337%) - XDK CRT memcpy
[[gnu::always_inline]] inline bool n_88600BC0(PPCContext& __restrict ctx, uint8_t* base) {
  const uint32_t dst = ctx.r3.u32, src = ctx.r4.u32, n = ctx.r5.u32, slot = ctx.r1.u32 - 8u;
  if (!detail::Straight(slot, 8u)) [[unlikely]] return false;
  if (n) {
    if (uint32_t(dst - src - 1u) < n - 1u) [[unlikely]] return false;
    if (!detail::Straight(dst, n) || !detail::Straight(src, n)) [[unlikely]] return false;
    if (uint64_t(uint32_t(slot + 7u - dst)) < uint64_t(n) + 7u) [[unlikely]] return false;
  }
  const uint64_t saved = __builtin_bswap64(ctx.r3.u64);
  std::memcpy(detail::Raw(base, slot), &saved, 8);
  if (n == 0) return true;
  detail::CardRange(base, dst, n);
  uint8_t* d = detail::Raw(base, dst);
  const uint8_t* p = detail::Raw(base, src);
  if (n <= 64u) {
    detail::CopySmall(d, p, n);
  } else if (n <= 128u) {
    detail::CopyMedium(d, p, n);
  } else if (uint32_t(src - dst) < n) {
    std::memmove(d, p, n);
  } else {
    std::memcpy(d, p, n);
  }
  return true;
}

// 10. sub_886018F0 (0.430%) - XDK CRT memset
[[gnu::always_inline]] inline bool n_886018F0(PPCContext& __restrict ctx, uint8_t* base) {
  if (ctx.r5.u64 >> 32) [[unlikely]] return false;
  const uint32_t dst = ctx.r3.u32, n = ctx.r5.u32;
  if (n == 0) return true;
  if (!detail::Straight(dst, n)) [[unlikely]] return false;
  detail::CardRange(base, dst, n);
  uint8_t* d = detail::Raw(base, dst);
  if (n <= 64u) {
    detail::FillSmall(d, ctx.r4.u8, n);
  } else {
    std::memset(d, int(ctx.r4.u8), n);
  }
  return true;
}

// 11. sub_885FC600 (0.019%) - XDK CRT memmove
[[gnu::always_inline]] inline bool n_885FC600(PPCContext& __restrict ctx, uint8_t* base) {
  if (ctx.r5.u64 >> 32) [[unlikely]] return false;
  const uint32_t dst = ctx.r3.u32, src = ctx.r4.u32, n = ctx.r5.u32;
  if (dst == src || n == 0) return true;
  if (!detail::Straight(dst, n) || !detail::Straight(src, n)) [[unlikely]] return false;
  // Original returns r3 = dst if (s32)dst < (s32)src (tail calls memcpy), else r3 = dst at end (decremented back).
  detail::CardRange(base, dst, n);
  uint8_t* d = detail::Raw(base, dst);
  const uint8_t* p = detail::Raw(base, src);
  if (n <= 64u) {
    detail::CopySmall(d, p, n);
  } else if (n <= 128u) {
    detail::CopyMedium(d, p, n);
  } else {
    std::memmove(d, p, n);
  }
  return true;
}

// 12. sub_88601048 (0.017%) - XDK CRT small/unaligned memcpy
[[gnu::always_inline]] inline bool n_88601048(PPCContext& __restrict ctx, uint8_t* base) {
  const uint64_t d64 = ctx.r3.u64, s64 = ctx.r4.u64, n64 = ctx.r5.u64;
  if (n64 >= 0x80000000ull) [[unlikely]] return false;
  const uint32_t d = uint32_t(d64), src = uint32_t(s64), n = uint32_t(n64);
  if (n != 0) {
    if (!detail::Straight(d, n) || !detail::Straight(src, n)) [[unlikely]] return false;
    if (uint32_t(d - src) - 1u < n - 1u) [[unlikely]] return false;
  }
  const uint32_t mis = d & 3u;
  const uint32_t head = mis ? (n < 4u - mis ? n : 4u - mis) : 0u;
  const uint32_t words = (n - head) >> 2;
  uint32_t last = 0;
  if (words != 0) {
    const uint8_t* q = detail::Raw(base, src + head + 4u * (words - 1u));
    last = uint32_t(q[0]) << 24 | uint32_t(q[1]) << 16 | uint32_t(q[2]) << 8 | uint32_t(q[3]);
  }
  if (n != 0) {
    detail::CardRange(base, d, n);
    uint8_t* dp = detail::Raw(base, d);
    const uint8_t* sp = detail::Raw(base, src);
    if (n <= 64u)
      detail::CopySmall(dp, sp, n);
    else if (n <= 128u)
      detail::CopyMedium(dp, sp, n);
    else if (uint32_t(src - d) < n)
      std::memmove(dp, sp, n);
    else
      std::memcpy(dp, sp, n);
  }
  ctx.r4.u64 = s64 + n64;
  ctx.r5.u64 = n64 - head;
  ctx.r6.u64 = d64 + n64;
  if (words != 0) {
    ctx.r7.u64 = last;
    if ((src + head) & 3u) {
      ctx.r8.u64 = (last >> 8) & 0xFFu;
      ctx.r9.u64 = (last >> 16) & 0xFFu;
      ctx.r10.u64 = last >> 24;
    }
  }
  return true;
}

// 13. sub_885FC208 (0.214%) - XDK CRT sin (exact TDU2 rodata constants from 0x88FFE238 / 0x8800AF78 / 0x88FFEB38)
[[gnu::always_inline]] inline bool n_885FC208(PPCContext& __restrict ctx, uint8_t* base) {
  const uint32_t sp = ctx.r1.u32;
  if (!detail::Straight(sp - 32u, 32u)) [[unlikely]] return false;
  const double x = ctx.f1.f64;
  ctx.fpscr.disableFlushMode();
  detail::Fence();

  const double c8 = detail::D64(0x3FD45F306DC9C883ull);
  const double c16 = detail::D64(0x41AA39DE00000000ull);
  const double c40 = detail::D64(0x400921FB54400000ull);
  const double c48 = detail::D64(0x3DE0B4611A600000ull);
  const double c56 = detail::D64(0xBFC5555555555555ull);
  const double c64 = detail::D64(0x3F811111111110B0ull);
  const double c72 = detail::D64(0xBF2A01A01A013E1Aull);
  const double c80 = detail::D64(0x3EC71DE3A524F063ull);
  const double c88 = detail::D64(0xBE5AE6454B5DC0ABull);
  const double c96 = detail::D64(0x3DE6123C686AD430ull);
  const double c104 = detail::D64(0xBD6AE420DC08499Cull);
  const double c112 = detail::D64(0x3CE880FF6993DF95ull);
  const double one = 1.0;
  const double big = detail::D64(0xFFF8000000000000ull);

  const uint64_t abs_bits = detail::U64(x) & 0x7FFFFFFFFFFFFFFFull;
  const double f0 = detail::D64(abs_bits);
  const double scaled = c8 * f0;
  const int64_t rounded = ::rex::ppc::fctid(scaled);
  const double f12 = ::rex::ppc::GeZeroAnyMode(x) ? 1.0 : -1.0;
  const double n = double(rounded);
  const double r1 = -std::fma(c40, n, -f0);
  const int64_t z = ::rex::ppc::fctidz(n);
  const uint64_t trunc_bits = uint64_t(z);
  const bool odd = (z & 1) != 0;
  const double f9 = -std::fma(c48, n, -r1);
  const double sq = f9 * f9;
  double p = std::fma(c112, sq, c104);
  p = std::fma(p, sq, c96);
  p = std::fma(p, sq, c88);
  p = std::fma(p, sq, c80);
  p = std::fma(p, sq, c72);
  p = std::fma(p, sq, c64);
  p = std::fma(p, sq, c56);
  p = std::fma(p, sq, one);
  double v = p * f9;
  if (odd) v = -v;
  v = v * f12;
  double result = (abs_bits == 0) ? x : (::rex::ppc::GeZeroAnyMode(f0 - c16) ? big : v);
  detail::Pin(result);

  uint8_t* d = detail::Raw(base, sp - 32u);
  detail::St64(d, trunc_bits);
  detail::St64(d + 8, abs_bits);
  ctx.f1.f64 = result;
  return true;
}

// 14. sub_885FDBC0 (0.069%) - XDK CRT exp (exact TDU2 rodata constants from 0x88FFE348)
[[gnu::always_inline]] inline bool n_885FDBC0(PPCContext& __restrict ctx, uint8_t* base) {
  const uint32_t sp = ctx.r1.u32;
  if (!detail::Straight(sp - 16u, 8u)) [[unlikely]] return false;
  const double x = ctx.f1.f64;
  ctx.fpscr.disableFlushMode();
  detail::Fence();

  const double c0 = detail::D64(0x40862E42FEFA39F8ull);
  const double c8 = detail::D64(0xC086232BDD7ABCDAull);
  const double c16 = detail::D64(0x7FF0000000000000ull);
  const double c32 = detail::D64(0x3FF71547652B8ECBull);
  const double c40 = detail::D64(0x3FE6300000000000ull);
  const double c48 = detail::D64(0xBF2BD0105C610CA8ull);
  const double c56 = 0.25;
  const double c64 = detail::D64(0x3F7C70E46FB3F6E0ull);
  const double c72 = detail::D64(0x3EF152A46F58DC1Cull);
  const double c80 = 0.5;
  const double c88 = detail::D64(0x3FAC718E714251B3ull);
  const double c96 = detail::D64(0x3F403F996FDE3809ull);

  const double scaled = c32 * x;
  const double n = double(::rex::ppc::fctid(scaled));
  double f13 = -std::fma(c40, n, -x);
  const int64_t whole = ::rex::ppc::fctiwz(n);
  const uint32_t r10 = uint32_t(uint64_t(whole)) + 1u;
  f13 = -std::fma(c48, n, -f13);
  double f12 = f13 * f13;
  double f11 = std::fma(c72, f12, c64);
  const double f10 = std::fma(c96, f12, c88);
  f11 = std::fma(f11, f12, c56);
  f12 = std::fma(f10, f12, c80);
  f13 = f11 * f13;
  f12 = f12 - f13;
  f13 = f13 / f12;
  double f0 = f13 + 0.5;
  uint64_t mem = uint64_t(whole);
  if (r10 != 0) {
    uint64_t b = detail::U64(f0);
    const uint32_t hi = uint32_t(b >> 48);
    const uint32_t keep = hi & 32783u;
    const int32_t e = int32_t((hi >> 4) & 0x7FFu) - 1022;
    uint32_t r = uint32_t(e) + r10;
    r += 1022u;
    r <<= 4;
    r |= keep;
    b = (b & 0x0000FFFFFFFFFFFFull) | (uint64_t(uint16_t(r)) << 48);
    f0 = detail::D64(b);
    mem = b;
  }
  f0 = ::rex::ppc::GeZeroAnyMode(x - c0) ? c16 : f0;
  double result = ::rex::ppc::GeZeroAnyMode(c8 - x) ? 0.0 : f0;
  detail::Pin(result);

  detail::St64(detail::Raw(base, sp - 16u), mem);
  ctx.f1.f64 = result;
  return true;
}

// 15. sub_886CB2D0 (0.647% of ALL TDU2_DLL arcs) - XMemSet128:
//     r3 = dst (128-aligned), r4 = fill byte (low 8 bits), r5 = size (rounded down to multiple of 128).
[[gnu::always_inline]] inline bool n_886CB2D0(PPCContext& __restrict ctx, uint8_t* base) {
  const uint32_t dst = ctx.r3.u32;
  const uint32_t n = ctx.r5.u32 & ~127u;
  if (n == 0) return true;
  if ((dst & 127u) || !detail::Straight(dst, n)) [[unlikely]] return false;
  detail::CardRange(base, dst, n);
  std::memset(detail::Raw(base, dst), int(ctx.r4.u8), n);
  return true;
}

// 16. sub_886CB6F0 (0.491% of ALL TDU2_DLL arcs) - XMemCpy:
//     r3 = dst, r4 = src, r5 = count; returns r3 = dst.
[[gnu::always_inline]] inline bool n_886CB6F0(PPCContext& __restrict ctx, uint8_t* base) {
  const uint32_t dst = ctx.r3.u32, src = ctx.r4.u32, n = ctx.r5.u32;
  if (n == 0) return true;
  if (!detail::Straight(dst, n) || !detail::Straight(src, n)) [[unlikely]] return false;
  if (detail::Overlap(dst, n, src, n)) [[unlikely]] return false;
  detail::CardRange(base, dst, n);
  uint8_t* d = detail::Raw(base, dst);
  const uint8_t* p = detail::Raw(base, src);
  if (n <= 64u) {
    detail::CopySmall(d, p, n);
  } else if (n <= 128u) {
    detail::CopyMedium(d, p, n);
  } else {
    std::memcpy(d, p, n);
  }
  return true;
}

// 17. sub_886CAEB0 (0.174% of ALL TDU2_DLL arcs) - XMemSet:
//     r3 = dst, r4 = fill byte (low 8 bits), r5 = count; returns r3 = dst.
[[gnu::always_inline]] inline bool n_886CAEB0(PPCContext& __restrict ctx, uint8_t* base) {
  const uint32_t dst = ctx.r3.u32, n = ctx.r5.u32;
  if (n == 0) return true;
  if (!detail::Straight(dst, n)) [[unlikely]] return false;
  detail::CardRange(base, dst, n);
  uint8_t* d = detail::Raw(base, dst);
  if (n <= 64u) {
    detail::FillSmall(d, ctx.r4.u8, n);
  } else {
    std::memset(d, int(ctx.r4.u8), n);
  }
  return true;
}

// 18. sub_889A8A08 (30.4% of XT@889AB4A0 audio thread on Switch!) - 16-bit PCM linear-interp resampler + volume ramp:
//     r3 = voice_obj, r4 = out_desc, r5 = pitch_inc, f1 = vol_step; returns r3 = samples written.
//     Eliminates 2x per-sample BE 64-bit guest stack round-trips (std/lfd/fcfid) and per-sample store cards.
[[gnu::always_inline]] inline bool n_889A8A08(PPCContext& __restrict ctx, uint8_t* base) {
  const uint32_t obj = ctx.r3.u32;
  const uint32_t desc = ctx.r4.u32;
  const int32_t pitch_inc = ctx.r5.s32;
  const double vol_step = ctx.f1.f64;

  if (!detail::Straight(obj, 96u) || !detail::Straight(desc, 28u)) [[unlikely]] return false;
  if (detail::Overlap(obj, 96u, desc, 28u)) [[unlikely]] return false;

  uint8_t* op = detail::Raw(base, obj);
  const uint8_t* dp_desc = detail::Raw(base, desc);

  const uint32_t out_base = detail::Ld32(dp_desc + 0);
  const uint32_t out_nch = detail::Ld32(dp_desc + 4);
  const uint32_t out_stride = detail::Ld32(dp_desc + 8);
  const uint32_t out_off = detail::Ld32(dp_desc + 24);
  const uint32_t n_out = out_stride - out_off;

  const int32_t rate_init = int32_t(detail::Ld32(op + 60));
  const float vol_init = detail::F32(detail::Ld32(op + 64));
  const uint32_t src_base = detail::Ld32(op + 68);
  const uint32_t src_nch = detail::Ld32(op + 72);
  const uint32_t src_stride = detail::Ld32(op + 76);
  const int32_t phase_init = int32_t(detail::Ld32(op + 80));
  const int32_t src_limit = int32_t(detail::Ld32(op + 84));
  const uint32_t src_off = detail::Ld32(op + 88);

  if (out_nch == 0u) {
    ctx.fpscr.disableFlushMode();
    detail::Fence();
    uint32_t vb;
    std::memcpy(&vb, &vol_init, 4);
    detail::St32(op + 64, rex::ppc::QuietSingleBits(vb));
    detail::St32(op + 80, uint32_t(phase_init));
    detail::St32(op + 60, uint32_t(rate_init));
    detail::CardRange(base, obj + 60u, 24u);
    ctx.r3.u64 = 0;
    return true;
  }

  // Validate bounds before modifying anything.
  if (out_nch > 8u || src_nch > 8u || n_out > 65536u || src_limit < 0 || src_limit > 262144) [[unlikely]]
    return false;
  if (rate_init < 0 || pitch_inc < 0 || phase_init < 0) [[unlikely]] return false;
  const int64_t rate_end = int64_t(rate_init) + int64_t(n_out) * int64_t(pitch_inc);
  if (rate_end > 0x7FFFFFFFll) [[unlikely]] return false;
  const int64_t max_step = rate_end >> 11;
  if (int64_t(phase_init) + int64_t(n_out) * max_step > 0x7FFFFFFFll) [[unlikely]] return false;

  const uint32_t prev_bytes = out_nch << 2;
  if (!detail::Straight(obj + 28u, prev_bytes)) [[unlikely]] return false;
  if (detail::Overlap(obj + 28u, prev_bytes, desc, 28u)) [[unlikely]] return false;

  const uint32_t out_ch_bytes = n_out << 2;
  const uint32_t src_ch_bytes = uint32_t(src_limit) << 1;
  uint32_t dst_addrs[8];
  uint32_t src_addrs[8];
  for (uint32_t ch = 0; ch < out_nch; ++ch) {
    const uint64_t dst_el = uint64_t(out_stride) * ch + out_off;
    if (dst_el > 0x3FFFFFFFull) [[unlikely]] return false;
    const uint32_t da = out_base + uint32_t(dst_el << 2);
    if (!detail::Straight(da, out_ch_bytes)) [[unlikely]] return false;
    if (detail::Overlap(da, out_ch_bytes, obj, 96u) ||
        detail::Overlap(da, out_ch_bytes, desc, 28u)) [[unlikely]]
      return false;
    dst_addrs[ch] = da;
    if (ch < src_nch) {
      const uint64_t src_el = uint64_t(src_stride) * ch + src_off;
      if (src_el > 0x7FFFFFFFull) [[unlikely]] return false;
      const uint32_t sa = src_base + uint32_t(src_el << 1);
      if (!detail::Straight(sa, src_ch_bytes)) [[unlikely]] return false;
      if (detail::Overlap(da, out_ch_bytes, sa, src_ch_bytes)) [[unlikely]] return false;
      src_addrs[ch] = sa;
    }
  }
  // If extra output channels copy channel 0, ensure no overlap with ch 0.
  for (uint32_t ch = src_nch; ch < out_nch; ++ch) {
    if (detail::Overlap(dst_addrs[ch], out_ch_bytes, dst_addrs[0], out_ch_bytes)) [[unlikely]] return false;
  }

  ctx.fpscr.disableFlushMode();
  detail::Fence();

  constexpr float kInv32768 = 1.0f / 32768.0f;
  double final_vol = double(vol_init);
  int32_t final_phase = phase_init;
  int32_t final_rate = rate_init;
  uint32_t written = 0;

  for (uint32_t ch = 0; ch < out_nch; ++ch) {
    uint8_t* dst_p = detail::Raw(base, dst_addrs[ch]);
    if (ch >= src_nch) {
      if (written) {
        const uint32_t copy_bytes = written << 2;
        detail::CardRange(base, dst_addrs[ch], copy_bytes);
        std::memcpy(dst_p, detail::Raw(base, dst_addrs[0]), copy_bytes);
      }
      const uint32_t p0 = detail::Ld32(op + 28u);
      detail::St32(op + 28u + (ch << 2), p0);
      continue;
    }

    const uint8_t* src_p = detail::Raw(base, src_addrs[ch]);
    float prev_f = detail::F32(detail::Ld32(op + 28u + (ch << 2)));
    double vol_d = double(vol_init);
    int32_t phase = phase_init;
    int32_t rate = rate_init;
    int32_t idx = phase >> 15;
    uint32_t i = 0;

    for (; i < n_out; ++i) {
      if (idx >= src_limit) break;
      const uint32_t frac_i = uint32_t(phase) & 0x7FFFu;
      rate += pitch_inc;
      phase += (rate >> 11);
      const int32_t next_idx = phase >> 15;
      const float cur_f = float(int16_t(detail::Ld16(src_p + (uint32_t(idx) << 1))));
      const float frac_f = float(int32_t(frac_i));
      const float dst_f = detail::F32(detail::Ld32(dst_p + (i << 2)));
      const float diff = cur_f - prev_f;
      const float prod = diff * frac_f;
      const float interp = std::fmaf(prod, kInv32768, prev_f);
      const float out_f = std::fmaf(interp, float(vol_d), dst_f);
      uint32_t ob;
      std::memcpy(&ob, &out_f, 4);
      detail::St32(dst_p + (i << 2), ob);
      vol_d = double(float(vol_d + vol_step));
      if (idx < next_idx) {
        prev_f = cur_f;
        idx = next_idx;
      }
    }

    if (i) detail::CardRange(base, dst_addrs[ch], i << 2);
    uint32_t pb;
    std::memcpy(&pb, &prev_f, 4);
    detail::St32(op + 28u + (ch << 2), pb);
    written = i;
    final_vol = vol_d;
    final_phase = phase;
    final_rate = rate;
  }

  const float fv = float(final_vol);
  uint32_t fvb;
  std::memcpy(&fvb, &fv, 4);
  detail::St32(op + 64, fvb);
  detail::St32(op + 80, uint32_t(final_phase));
  detail::St32(op + 60, uint32_t(final_rate));
  detail::CardRange(base, obj + 28u, 56u);
  ctx.r3.u64 = uint64_t(written);
  return true;
}

// 19. sub_881A9A40 (8.3% of XT@889AB4A0 audio thread on Switch!) - 3D audio source k-center clustering:
//     r3 = mgr (16-byte aligned), f1 = min_threshold.
//     Replaces 60-insn stack-bouncing VMX distance-sq blocks with pure scalar ARM64 float math.
[[gnu::always_inline]] inline bool n_881A9A40(PPCContext& __restrict ctx, uint8_t* base) {
  const uint32_t mgr = ctx.r3.u32;
  const float threshold = float(ctx.f1.f64);
  if ((mgr & 15u) != 0u) [[unlikely]] return false;
  if (!detail::Straight(mgr, 28688u)) [[unlikely]] return false;
  if (!detail::Straight(ctx.r1.u32 - 544u, 544u)) [[unlikely]] return false;

  uint8_t* mp = detail::Raw(base, mgr);
  int32_t n_items = int32_t(detail::Ld32(mp + 28676u));
  if (n_items == 0) return true;
  if (n_items < 0 || n_items > 256) [[unlikely]] return false;

  int32_t max_k = int32_t(detail::Ld32(mp + 28684u));
  const int32_t eff_k = max_k > 0 ? max_k : 16;
  if (eff_k > 64) [[unlikely]] return false;
  const uint32_t cluster_end = 18864u + uint32_t(eff_k) * 640u;
  if (!detail::Straight(mgr, cluster_end)) [[unlikely]] return false;

  ctx.fpscr.disableFlushMode();
  detail::Fence();

  // Preserve caller's stack frame around guest sub-calls (matches stwu r1,-544(r1)).
  const uint32_t saved_r1 = ctx.r1.u32;
  ctx.r1.u32 = saved_r1 - 544u;

  uint8_t used[256] = {};
  used[0] = 1;

  // Initialize cluster 0 from item 0.
  ctx.r3.u64 = uint64_t(mgr + 18864u);
  ctx.r4.u64 = uint64_t(mgr + 2048u);
  ::__imp__sub_881A9808(ctx, base);

  max_k = int32_t(detail::Ld32(mp + 28684u));
  if (max_k <= 0) {
    max_k = 16;
    detail::St32(mp + 28684u, 16u);
    REX_CARD(mgr + 28684u);
  }

  constexpr float kFltMax = 3.402823466e+38f;  // 0x7F7FFFFF from 0x880E76EC
  int32_t num_clusters = 1;

  // Phase 1: Farthest-point cluster seeding (c = 1 .. max_k - 1).
  while (num_clusters < max_k) {
    n_items = int32_t(detail::Ld32(mp + 28676u));
    if (n_items <= 0) break;
    if (n_items > 256) n_items = 256;

    // Cache cluster centers & squared radii once per seeding step.
    float cx[64], cy[64], cz[64], cr2[64];
    for (int32_t c = 0; c < num_clusters; ++c) {
      const uint8_t* cp = mp + 18864u + uint32_t(c) * 640u;
      cx[c] = detail::F32(detail::Ld32(cp + 16u));
      cy[c] = detail::F32(detail::Ld32(cp + 20u));
      cz[c] = detail::F32(detail::Ld32(cp + 24u));
      const float r = detail::F32(detail::Ld32(cp + 52u));
      cr2[c] = r * r;
    }

    float best_dist = threshold;
    int32_t best_idx = -1;
    for (int32_t i = 0; i < n_items; ++i) {
      if (used[i]) continue;
      const uint8_t* ip = mp + 2048u + uint32_t(i) * 64u;
      const float ix = detail::F32(detail::Ld32(ip + 0u));
      const float iy = detail::F32(detail::Ld32(ip + 4u));
      const float iz = detail::F32(detail::Ld32(ip + 8u));
      const float iw = detail::F32(detail::Ld32(ip + 40u));
      float min_d = kFltMax;
      for (int32_t c = 0; c < num_clusters; ++c) {
        const float dx = cx[c] - ix;
        const float dy = cy[c] - iy;
        const float dz = cz[c] - iz;
        const float d2 = (dx * dx + dy * dy) + dz * dz;
        const float score = (cr2[c] * d2) * iw;
        if (score < min_d) min_d = score;
      }
      if (min_d > best_dist) {
        best_dist = min_d;
        best_idx = i;
      }
    }

    if (best_idx < 0) break;
    const uint32_t c_addr = mgr + 18864u + uint32_t(num_clusters) * 640u;
    uint8_t* cp = mp + 18864u + uint32_t(num_clusters) * 640u;
    detail::St32(cp + 0u, 0u);
    detail::St32(cp + 4u, 0u);
    detail::CardRange(base, c_addr, 8u);
    used[best_idx] = 1;
    ctx.r3.u64 = uint64_t(c_addr);
    ctx.r4.u64 = uint64_t(mgr + 2048u + uint32_t(best_idx) * 64u);
    ::__imp__sub_881A9808(ctx, base);
    ++num_clusters;
    max_k = int32_t(detail::Ld32(mp + 28684u));
    if (max_k > 64) max_k = 64;
  }

  detail::St32(mp + 28680u, uint32_t(num_clusters));
  REX_CARD(mgr + 28680u);

  // Phase 2: Assign every item to its nearest cluster's singly-linked list.
  n_items = int32_t(detail::Ld32(mp + 28676u));
  if (n_items > 0) {
    if (num_clusters > 1) {
      float cx[64], cy[64], cz[64], cr2[64];
      for (int32_t c = 0; c < num_clusters; ++c) {
        const uint8_t* cp = mp + 18864u + uint32_t(c) * 640u;
        cx[c] = detail::F32(detail::Ld32(cp + 16u));
        cy[c] = detail::F32(detail::Ld32(cp + 20u));
        cz[c] = detail::F32(detail::Ld32(cp + 24u));
        const float r = detail::F32(detail::Ld32(cp + 52u));
        cr2[c] = r * r;
      }
      for (int32_t i = 0; i < n_items; ++i) {
        const uint32_t item_addr = mgr + 2048u + uint32_t(i) * 64u;
        uint8_t* ip = mp + 2048u + uint32_t(i) * 64u;
        const float ix = detail::F32(detail::Ld32(ip + 0u));
        const float iy = detail::F32(detail::Ld32(ip + 4u));
        const float iz = detail::F32(detail::Ld32(ip + 8u));
        const float iw = detail::F32(detail::Ld32(ip + 40u));
        float min_d = kFltMax;
        int32_t best_c = -1;
        for (int32_t c = 0; c < num_clusters; ++c) {
          const float dx = cx[c] - ix;
          const float dy = cy[c] - iy;
          const float dz = cz[c] - iz;
          const float d2 = (dx * dx + dy * dy) + dz * dz;
          const float score = (cr2[c] * d2) * iw;
          if (score < min_d) {
            min_d = score;
            best_c = c;
          }
        }
        if (best_c < 0) best_c = 0;
        const uint32_t c_off = 18864u + uint32_t(best_c) * 640u;
        uint8_t* cp = mp + c_off;
        const uint32_t old_head = detail::Ld32(cp + 0u);
        detail::St32(ip + 48u, old_head);
        detail::St32(cp + 0u, item_addr);
        detail::St32(cp + 4u, detail::Ld32(cp + 4u) + 1u);
      }
      detail::CardRange(base, mgr + 2048u, uint32_t(n_items) * 64u);
      detail::CardRange(base, mgr + 18864u, uint32_t(num_clusters) * 640u);
    } else {
      uint8_t* c0 = mp + 18864u;
      uint32_t head = detail::Ld32(c0 + 0u);
      uint32_t cnt = detail::Ld32(c0 + 4u);
      for (int32_t i = 0; i < n_items; ++i) {
        const uint32_t item_addr = mgr + 2048u + uint32_t(i) * 64u;
        detail::St32(mp + 2048u + uint32_t(i) * 64u + 48u, head);
        head = item_addr;
        ++cnt;
      }
      detail::St32(c0 + 0u, head);
      detail::St32(c0 + 4u, cnt);
      detail::CardRange(base, mgr + 2048u, uint32_t(n_items) * 64u);
      detail::CardRange(base, mgr + 18864u, 8u);
    }
  }

  // Phase 3: Finalize each cluster via sub_88FBBAE0.
  const int32_t final_clusters = int32_t(detail::Ld32(mp + 28680u));
  for (int32_t c = 0; c < final_clusters; ++c) {
    ctx.r3.u64 = uint64_t(mgr + 18864u + uint32_t(c) * 640u);
    ::__imp__sub_88FBBAE0(ctx, base);
  }

  ctx.r1.u32 = saved_r1;
  return true;
}

}  // namespace tdu2::natives

#include "tdu2_gfx_tweaks.h"
#include "tdu2_hot_natives2.h"
