// tdu2-nx: Round 6 Internal Engine Native Rewrites (+23.1% of ALL real-Switch TDU2 guest execution!):
//   1. sub_886DB588 (12.264%, #1 hotspot!) - XDK LDI::DecodeAlignedBlock (XMemDecompress LZX aligned block decoder)
//   2. sub_886DAE28 ( 1.004%, #11 hotspot) - XDK LDI::DecodeVerbatimBlock (XMemDecompress LZX verbatim block decoder)
//   3. sub_889CD3F8 ( 7.255%, #3 hotspot!) - Eden edRender Command Buffer Dispatcher (direct jump-table switch)
//   4. sub_882DE928 ( 1.322%, #9 hotspot!) - Eden RenderStateCache::FlushDirtyShaderConstants (NEON + direct inline)
//   5. sub_881CB6F0 ( 1.221%, #10 hotspot) - TransformVec3 + SphereInFrustum (inline NEON/float frustum cull)
//   6. sub_889DA738                        - SphereInFrustum standalone native
// Combined with tdu2_dll_natives.h (19.2%), >42% of ALL TestDrive2_DLL guest execution now runs as native ARM64!
#pragma once

#include <atomic>
#include <cmath>
#include <cstdint>
#include <cstring>

#if defined(__aarch64__)
#include <arm_neon.h>
#endif

// Forward declarations for edRender command buffer dispatcher (sub_889CD3F8) and helpers.
DECLARE_REX_FUNC(sub_889BBFB0);
DECLARE_REX_FUNC(sub_889CD350);
DECLARE_REX_FUNC(RtlLeaveCriticalSection);
DECLARE_REX_FUNC(sub_8839B768);
DECLARE_REX_FUNC(sub_8839B840);

// All 70 edRender opcode handlers from dispatch table 0x880B6A00.
DECLARE_REX_FUNC(sub_889BD330);
DECLARE_REX_FUNC(sub_889BB628);
DECLARE_REX_FUNC(sub_889BB5F0);
DECLARE_REX_FUNC(sub_889BB5B8);
DECLARE_REX_FUNC(sub_889BB598);
DECLARE_REX_FUNC(sub_889BB560);
DECLARE_REX_FUNC(sub_889BB528);
DECLARE_REX_FUNC(sub_889BC838);
DECLARE_REX_FUNC(sub_889BC7A0);
DECLARE_REX_FUNC(sub_889BCB10);
DECLARE_REX_FUNC(sub_889BD1D0);
DECLARE_REX_FUNC(sub_889BCAF0);
DECLARE_REX_FUNC(sub_889BCAD0);
DECLARE_REX_FUNC(sub_889BD548);
DECLARE_REX_FUNC(sub_889BC040);
DECLARE_REX_FUNC(sub_889BB908);
DECLARE_REX_FUNC(sub_889BB8D8);
DECLARE_REX_FUNC(sub_889BC750);
DECLARE_REX_FUNC(sub_889BD378);
DECLARE_REX_FUNC(sub_889BC8D0);
DECLARE_REX_FUNC(sub_889BD360);
DECLARE_REX_FUNC(sub_889BD3D8);
DECLARE_REX_FUNC(sub_889BB738);
DECLARE_REX_FUNC(sub_889BB730);
DECLARE_REX_FUNC(sub_889BD5A0);
DECLARE_REX_FUNC(sub_889BD030);
DECLARE_REX_FUNC(sub_889BE0F8);
DECLARE_REX_FUNC(sub_889BD350);
DECLARE_REX_FUNC(sub_889BB878);
DECLARE_REX_FUNC(sub_889BC700);
DECLARE_REX_FUNC(sub_889BD348);
DECLARE_REX_FUNC(sub_889BD558);
DECLARE_REX_FUNC(sub_889BB840);
DECLARE_REX_FUNC(sub_889BD490);
DECLARE_REX_FUNC(sub_889BBDC8);
DECLARE_REX_FUNC(sub_889BCF08);
DECLARE_REX_FUNC(sub_889BC520);
DECLARE_REX_FUNC(sub_889BB758);
DECLARE_REX_FUNC(sub_889BB880);
DECLARE_REX_FUNC(sub_889BBD70);
DECLARE_REX_FUNC(sub_889BC4D8);
DECLARE_REX_FUNC(sub_889BC058);
DECLARE_REX_FUNC(sub_889BD270);
DECLARE_REX_FUNC(sub_889BDCF8);
DECLARE_REX_FUNC(sub_889BD1E8);
DECLARE_REX_FUNC(sub_889BCB68);
DECLARE_REX_FUNC(sub_889BB950);
DECLARE_REX_FUNC(sub_889BB460);
DECLARE_REX_FUNC(sub_889BB4C8);
DECLARE_REX_FUNC(sub_889BB1B0);
DECLARE_REX_FUNC(sub_889BC618);
DECLARE_REX_FUNC(sub_889BD468);
DECLARE_REX_FUNC(sub_889BB698);
DECLARE_REX_FUNC(sub_889BDC20);
DECLARE_REX_FUNC(sub_889BDC08);
DECLARE_REX_FUNC(sub_889BDD80);
DECLARE_REX_FUNC(sub_889BE018);
DECLARE_REX_FUNC(sub_889BE270);
DECLARE_REX_FUNC(sub_889BDD60);
DECLARE_REX_FUNC(sub_889BDFF8);
DECLARE_REX_FUNC(sub_889BDED0);
DECLARE_REX_FUNC(sub_889BE110);
DECLARE_REX_FUNC(sub_889BDAC8);
DECLARE_REX_FUNC(sub_889BE7B0);
DECLARE_REX_FUNC(sub_889BD610);
DECLARE_REX_FUNC(sub_889BD600);
DECLARE_REX_FUNC(sub_889BDAF8);
DECLARE_REX_FUNC(sub_889BDC80);
DECLARE_REX_FUNC(sub_889BDC38);
DECLARE_REX_FUNC(sub_889BDE58);
DECLARE_REX_FUNC(sub_889BD8D8);
DECLARE_REX_FUNC(sub_889BD958);
DECLARE_REX_FUNC(sub_889BDDD8);

namespace tdu2::natives {

namespace lzx_detail {

[[gnu::always_inline]] inline int16_t LdS16(const uint8_t* p) {
  uint16_t v;
  std::memcpy(&v, p, 2);
  return int16_t(__builtin_bswap16(v));
}

[[gnu::always_inline]] inline float LdF32P(const uint8_t* p) {
  uint32_t u = detail::Ld32(p);
  float f;
  std::memcpy(&f, &u, 4);
  return f;
}

[[gnu::always_inline]] inline void CopyMatch(uint8_t* win, uint32_t out_pos, uint32_t match_pos,
                                             uint32_t match_len) {
  const uint32_t dist = out_pos - match_pos;
  uint8_t* dst = win + out_pos;
  const uint8_t* src = win + match_pos;
  if (dist >= match_len) [[likely]] {
    std::memcpy(dst, src, match_len);
  } else if (dist >= 16u) {
    uint32_t rem = match_len;
    while (rem >= 16u) {
      std::memcpy(dst, src, 16u);
      dst += 16u;
      src += 16u;
      rem -= 16u;
    }
    if (rem) std::memcpy(dst, src, rem);
  } else if (dist == 1u) {
    std::memset(dst, src[0], match_len);
  } else {
    for (uint32_t i = 0; i < match_len; ++i) {
      dst[i] = src[i];
    }
  }
}

[[gnu::always_inline]] inline void ConsumeBits(uint32_t& bitbuf, int8_t& bitcnt,
                                               const uint8_t*& src, uint32_t& src_ea,
                                               uint32_t nbits) {
  bitbuf = (nbits >= 32u) ? 0u : (bitbuf << nbits);
  bitcnt = int8_t(int32_t(bitcnt) - int32_t(nbits));
  if (bitcnt <= 0) {
    const uint32_t w = uint32_t(src[0]) | (uint32_t(src[1]) << 8);
    src += 2;
    src_ea += 2;
    const uint32_t sh = uint32_t(-int32_t(bitcnt));
    if (sh < 32u) bitbuf |= (w << sh);
    bitcnt = int8_t(int32_t(bitcnt) + 16);
  }
}

[[gnu::always_inline]] inline uint32_t ReadBitsMulti(uint32_t& bitbuf, int8_t& bitcnt,
                                                     const uint8_t*& src, uint32_t& src_ea,
                                                     uint32_t nbits) {
  const uint32_t val = (nbits == 0u || nbits > 32u) ? 0u : (bitbuf >> (32u - nbits));
  bitbuf = (nbits >= 32u) ? 0u : (bitbuf << nbits);
  bitcnt = int8_t(int32_t(bitcnt) - int32_t(nbits));
  while (bitcnt <= 0) {
    const uint32_t w = uint32_t(src[0]) | (uint32_t(src[1]) << 8);
    src += 2;
    src_ea += 2;
    const uint32_t sh = uint32_t(-int32_t(bitcnt));
    if (sh < 32u) bitbuf |= (w << sh);
    bitcnt = int8_t(int32_t(bitcnt) + 16);
  }
  return val;
}

}  // namespace lzx_detail

// -----------------------------------------------------------------------------
// 1. sub_886DB588 (12.264% - #1 HOTTEST FUNCTION IN TDU2!):
//    XDK LDI::DecodeAlignedBlock (LZX aligned-offset Huffman block decoder)
// -----------------------------------------------------------------------------
inline bool n_886DB588(PPCContext& ctx, uint8_t* base) {
  const uint32_t s_ea = ctx.r3.u32;
  const int32_t orig_pos = ctx.r4.s32;
  const int32_t len = ctx.r5.s32;
  const int32_t end_pos = orig_pos + len;
  if (s_ea == 0u || orig_pos < 0 || len < 0 || end_pos < orig_pos) return false;
  if (!detail::Straight(s_ea, 12300u)) return false;

  uint8_t* const s = detail::Raw(base, s_ea);
  const uint32_t win_ea = detail::Ld32(s + 0u);
  const uint32_t win_mask = detail::Ld32(s + 8u);
  uint32_t src_ea = detail::Ld32(s + 11012u);
  const uint32_t src_end = detail::Ld32(s + 11016u);
  if (win_ea == 0u || src_ea == 0u) return false;
  if (!detail::Straight(win_ea, uint32_t(end_pos) + 512u)) return false;
  if (src_ea > src_end) return false;
  if (!detail::Straight(src_ea, (src_end - src_ea) + 16u)) return false;

  uint8_t* const win = detail::Raw(base, win_ea);
  const uint8_t* src = detail::Raw(base, src_ea);
  const uint8_t* const main_tbl = s + 24u;
  const uint8_t* const len_tbl = s + 2072u;
  const uint8_t* const main_len = s + 2584u;
  const uint8_t* const len_len = s + 3256u;
  const int8_t* const align_tbl = reinterpret_cast<const int8_t*>(s + 3508u);
  const uint8_t* const align_len = s + 3636u;
  const uint8_t* const main_tree = s + 3644u;
  const uint8_t* const len_tree = s + 9020u;
  const uint8_t* const extra_bits = s + 12004u;
  const uint8_t* const base_pos = s + 12056u;  // 3014 * 4

  uint32_t R0 = detail::Ld32(s + 12u);
  uint32_t R1 = detail::Ld32(s + 16u);
  uint32_t R2 = detail::Ld32(s + 20u);
  uint32_t bitbuf = detail::Ld32(s + 11952u);
  int8_t bitcnt = int8_t(s[11956u]);
  int32_t out_pos = orig_pos;

  while (out_pos < end_pos) {
    int32_t sym = lzx_detail::LdS16(main_tbl + ((bitbuf >> 21) & 0x7FEu));
    if (sym < 0) {
      uint32_t mask = 1u << 21;
      do {
        const uint32_t bit = (bitbuf & mask) ? 1u : 0u;
        mask >>= 1;
        const uint32_t idx = (bit - (uint32_t(sym) << 1)) << 1;
        sym = lzx_detail::LdS16(main_tree + idx);
      } while (sym < 0);
    }

    if (src_ea >= src_end) {
      detail::St32(s + 12u, R0);
      detail::St32(s + 16u, R1);
      detail::St32(s + 20u, R2);
      detail::CardRange(base, s_ea + 12u, 12u);
      if (out_pos > orig_pos) {
        detail::CardRange(base, win_ea + uint32_t(orig_pos), uint32_t(out_pos - orig_pos));
      }
      ctx.r3.s64 = -1;
      return true;
    }

    lzx_detail::ConsumeBits(bitbuf, bitcnt, src, src_ea, main_len[sym]);

    const int32_t m = sym - 256;
    if (m < 0) {
      win[out_pos++] = uint8_t(m);
      continue;
    }

    uint32_t match_len_hdr = uint32_t(m & 7);
    if (match_len_hdr == 7u) {
      int32_t lsym = lzx_detail::LdS16(len_tbl + ((bitbuf >> 23) & 0x1FEu));
      if (lsym < 0) {
        uint32_t mask = 1u << 23;
        do {
          const uint32_t bit = (bitbuf & mask) ? 1u : 0u;
          mask >>= 1;
          const uint32_t idx = (bit - (uint32_t(lsym) << 1)) << 1;
          lsym = lzx_detail::LdS16(len_tree + idx);
        } while (lsym < 0);
      }
      lzx_detail::ConsumeBits(bitbuf, bitcnt, src, src_ea, len_len[lsym]);
      match_len_hdr = uint32_t(lsym + 7);
    }

    const int32_t pos_slot = int8_t(m >> 3);
    uint32_t match_offset;
    if (pos_slot > 2) {
      const uint32_t eb = extra_bits[pos_slot];
      if (eb >= 3u) {
        uint32_t verbatim = 0u;
        if (eb > 3u) {
          verbatim = lzx_detail::ReadBitsMulti(bitbuf, bitcnt, src, src_ea, eb - 3u);
        }
        const int32_t asym = int32_t(align_tbl[bitbuf >> 25]);
        lzx_detail::ConsumeBits(bitbuf, bitcnt, src, src_ea, align_len[asym]);
        match_offset = detail::Ld32(base_pos + uint32_t(pos_slot) * 4u) + (verbatim << 3) + uint32_t(asym);
      } else if (eb > 0u) {
        const uint32_t verbatim = lzx_detail::ReadBitsMulti(bitbuf, bitcnt, src, src_ea, eb);
        match_offset = detail::Ld32(base_pos + uint32_t(pos_slot) * 4u) + verbatim;
      } else {
        match_offset = detail::Ld32(base_pos + uint32_t(pos_slot) * 4u);
      }
      R2 = R1;
      R1 = R0;
      R0 = match_offset;
    } else {
      if (pos_slot == 0) {
        match_offset = R0;
      } else if (pos_slot == 1) {
        match_offset = R1;
        R1 = R0;
        R0 = match_offset;
      } else {
        match_offset = R2;
        R2 = R0;
        R0 = match_offset;
      }
    }

    const uint32_t match_len = match_len_hdr + 2u;
    const uint32_t match_pos = (uint32_t(out_pos) - match_offset) & win_mask;
    lzx_detail::CopyMatch(win, uint32_t(out_pos), match_pos, match_len);
    out_pos += int32_t(match_len);
  }

  detail::St32(s + 12u, R0);
  detail::St32(s + 16u, R1);
  detail::St32(s + 20u, R2);
  detail::St32(s + 11012u, src_ea);
  detail::St32(s + 11952u, bitbuf);
  s[11956u] = uint8_t(bitcnt);
  detail::St32(s + 11960u, uint32_t(out_pos) & win_mask);
  detail::CardRange(base, s_ea + 12u, 12u);
  detail::CardRange(base, s_ea + 11012u, 4u);
  detail::CardRange(base, s_ea + 11952u, 12u);
  if (out_pos > orig_pos) {
    detail::CardRange(base, win_ea + uint32_t(orig_pos), uint32_t(out_pos - orig_pos));
  }
  ctx.r3.s64 = int32_t(out_pos - end_pos);
  return true;
}

// -----------------------------------------------------------------------------
// 2. sub_886DAE28 (1.004% - #11 hotspot):
//    XDK LDI::DecodeVerbatimBlock (LZX verbatim Huffman block decoder)
// -----------------------------------------------------------------------------
inline bool n_886DAE28(PPCContext& ctx, uint8_t* base) {
  const uint32_t s_ea = ctx.r3.u32;
  const int32_t orig_pos = ctx.r4.s32;
  const int32_t len = ctx.r5.s32;
  const int32_t end_pos = orig_pos + len;
  if (s_ea == 0u || orig_pos < 0 || len < 0 || end_pos < orig_pos) return false;
  if (!detail::Straight(s_ea, 12300u)) return false;

  uint8_t* const s = detail::Raw(base, s_ea);
  const uint32_t win_ea = detail::Ld32(s + 0u);
  const uint32_t win_mask = detail::Ld32(s + 8u);
  uint32_t src_ea = detail::Ld32(s + 11012u);
  const uint32_t src_end = detail::Ld32(s + 11016u);
  if (win_ea == 0u || src_ea == 0u) return false;
  if (!detail::Straight(win_ea, uint32_t(end_pos) + 512u)) return false;
  if (src_ea > src_end) return false;
  if (!detail::Straight(src_ea, (src_end - src_ea) + 16u)) return false;

  uint8_t* const win = detail::Raw(base, win_ea);
  const uint8_t* src = detail::Raw(base, src_ea);
  const uint8_t* const main_tbl = s + 24u;
  const uint8_t* const len_tbl = s + 2072u;
  const uint8_t* const main_len = s + 2584u;
  const uint8_t* const len_len = s + 3256u;
  const uint8_t* const main_tree = s + 3644u;
  const uint8_t* const len_tree = s + 9020u;
  const uint8_t* const extra_bits = s + 12004u;
  const uint8_t* const base_pos = s + 12056u;  // 3014 * 4

  uint32_t R0 = detail::Ld32(s + 12u);
  uint32_t R1 = detail::Ld32(s + 16u);
  uint32_t R2 = detail::Ld32(s + 20u);
  uint32_t bitbuf = detail::Ld32(s + 11952u);
  int8_t bitcnt = int8_t(s[11956u]);
  int32_t out_pos = orig_pos;

  while (out_pos < end_pos) {
    int32_t sym = lzx_detail::LdS16(main_tbl + ((bitbuf >> 21) & 0x7FEu));
    if (sym < 0) {
      uint32_t mask = 1u << 21;
      do {
        const uint32_t bit = (bitbuf & mask) ? 1u : 0u;
        mask >>= 1;
        const uint32_t idx = (bit - (uint32_t(sym) << 1)) << 1;
        sym = lzx_detail::LdS16(main_tree + idx);
      } while (sym < 0);
    }

    if (src_ea >= src_end) {
      detail::St32(s + 12u, R0);
      detail::St32(s + 16u, R1);
      detail::St32(s + 20u, R2);
      detail::CardRange(base, s_ea + 12u, 12u);
      if (out_pos > orig_pos) {
        detail::CardRange(base, win_ea + uint32_t(orig_pos), uint32_t(out_pos - orig_pos));
      }
      ctx.r3.s64 = -1;
      return true;
    }

    lzx_detail::ConsumeBits(bitbuf, bitcnt, src, src_ea, main_len[sym]);

    const int32_t m = sym - 256;
    if (m < 0) {
      win[out_pos++] = uint8_t(m);
      continue;
    }

    uint32_t match_len_hdr = uint32_t(m & 7);
    if (match_len_hdr == 7u) {
      int32_t lsym = lzx_detail::LdS16(len_tbl + ((bitbuf >> 23) & 0x1FEu));
      if (lsym < 0) {
        uint32_t mask = 1u << 23;
        do {
          const uint32_t bit = (bitbuf & mask) ? 1u : 0u;
          mask >>= 1;
          const uint32_t idx = (bit - (uint32_t(lsym) << 1)) << 1;
          lsym = lzx_detail::LdS16(len_tree + idx);
        } while (lsym < 0);
      }
      lzx_detail::ConsumeBits(bitbuf, bitcnt, src, src_ea, len_len[lsym]);
      match_len_hdr = uint32_t(lsym + 7);
    }

    const int32_t pos_slot = int8_t(m >> 3);
    uint32_t match_offset;
    if (pos_slot > 2) {
      if (pos_slot > 3) {
        const uint32_t eb = extra_bits[pos_slot];
        const uint32_t verbatim = lzx_detail::ReadBitsMulti(bitbuf, bitcnt, src, src_ea, eb);
        match_offset = detail::Ld32(base_pos + uint32_t(pos_slot) * 4u) + verbatim;
      } else {
        match_offset = detail::Ld32(s + 12068u);  // base_pos[3]
      }
      R2 = R1;
      R1 = R0;
      R0 = match_offset;
    } else {
      if (pos_slot == 0) {
        match_offset = R0;
      } else if (pos_slot == 1) {
        match_offset = R1;
        R1 = R0;
        R0 = match_offset;
      } else {
        match_offset = R2;
        R2 = R0;
        R0 = match_offset;
      }
    }

    const uint32_t match_len = match_len_hdr + 2u;
    const uint32_t match_pos = (uint32_t(out_pos) - match_offset) & win_mask;
    lzx_detail::CopyMatch(win, uint32_t(out_pos), match_pos, match_len);
    out_pos += int32_t(match_len);
  }

  detail::St32(s + 12u, R0);
  detail::St32(s + 16u, R1);
  detail::St32(s + 20u, R2);
  detail::St32(s + 11012u, src_ea);
  detail::St32(s + 11952u, bitbuf);
  s[11956u] = uint8_t(bitcnt);
  detail::St32(s + 11960u, uint32_t(out_pos) & win_mask);
  detail::CardRange(base, s_ea + 12u, 12u);
  detail::CardRange(base, s_ea + 11012u, 4u);
  detail::CardRange(base, s_ea + 11952u, 12u);
  if (out_pos > orig_pos) {
    detail::CardRange(base, win_ea + uint32_t(orig_pos), uint32_t(out_pos - orig_pos));
  }
  ctx.r3.s64 = int32_t(out_pos - end_pos);
  return true;
}

// -----------------------------------------------------------------------------
// 3. sub_882DE928 (1.322% - #9 hotspot):
//    Eden RenderStateCache::FlushDirtyShaderConstants (NEON scan + direct inline n_8839B768/840)
// -----------------------------------------------------------------------------
inline bool n_882DE928(PPCContext& ctx, uint8_t* base) {
  const uint32_t cache_ea = ctx.r3.u32;
  if (cache_ea == 0u || !detail::Straight(cache_ea, 10800u)) return false;

  uint8_t* const cp = detail::Raw(base, cache_ea);
  const uint32_t dev_ea = detail::Ld32(cp + 16u);
  const uint32_t max_vs = detail::Ld32(cp + 2516u);
  const uint32_t min_vs = detail::Ld32(cp + 2520u);
  const uint32_t max_ps = detail::Ld32(cp + 2524u);
  const uint32_t min_ps = detail::Ld32(cp + 2528u);

  // Flush dirty VS float constants (dirty[i] at +460 + i*4, consts at +2544 + i*16)
  if (min_vs <= max_vs && max_vs < 256u) {
    uint32_t* const dirty = reinterpret_cast<uint32_t*>(cp + 460u);
    constexpr uint32_t kOneBE = 0x01000000u;
    uint32_t i = min_vs;
    while (i <= max_vs) {
#if defined(__aarch64__)
      while (i + 4u <= max_vs && vmaxvq_u32(vld1q_u32(dirty + i)) == 0u) {
        i += 4u;
      }
#endif
      if (dirty[i] != kOneBE) {
        ++i;
        continue;
      }
      const uint32_t start = i;
      dirty[i++] = 0u;
      while (i <= max_vs + 1u && dirty[i] == kOneBE) {
        dirty[i++] = 0u;
      }
      const uint32_t count = i - start;
      detail::CardRange(base, cache_ea + 460u + start * 4u, count * 4u);

      const uint32_t lo_blk = start >> 2;
      const uint32_t hi_blk = (start + count - 1u) >> 2;
      const uint32_t span = (hi_blk - lo_blk) > 63u ? 63u : (hi_blk - lo_blk);
      const uint64_t mask = (uint64_t(int64_t(0x8000000000000000ull) >> span)) >> lo_blk;

      ctx.r3.u64 = dev_ea;
      ctx.r4.u64 = start;
      ctx.r5.u64 = cache_ea + 2544u + start * 16u;
      ctx.r6.u64 = count;
      ctx.r7.u64 = mask;
      if (!n_8839B768(ctx, base)) [[unlikely]] {
        ::__imp__sub_8839B768(ctx, base);
      }
    }
  }

  // Flush dirty PS float constants (dirty[i] at +1488 + i*4, consts at +6640 + i*16)
  if (min_ps <= max_ps && max_ps < 256u) {
    uint32_t* const dirty = reinterpret_cast<uint32_t*>(cp + 1488u);
    constexpr uint32_t kOneBE = 0x01000000u;
    uint32_t i = min_ps;
    while (i <= max_ps) {
#if defined(__aarch64__)
      while (i + 4u <= max_ps && vmaxvq_u32(vld1q_u32(dirty + i)) == 0u) {
        i += 4u;
      }
#endif
      if (dirty[i] != kOneBE) {
        ++i;
        continue;
      }
      const uint32_t start = i;
      dirty[i++] = 0u;
      while (i <= max_ps + 1u && dirty[i] == kOneBE) {
        dirty[i++] = 0u;
      }
      const uint32_t count = i - start;
      detail::CardRange(base, cache_ea + 1488u + start * 4u, count * 4u);

      const uint32_t lo_blk = start >> 2;
      const uint32_t hi_blk = (start + count - 1u) >> 2;
      const uint32_t span = (hi_blk - lo_blk) > 63u ? 63u : (hi_blk - lo_blk);
      const uint64_t mask = (uint64_t(int64_t(0x8000000000000000ull) >> span)) >> lo_blk;

      ctx.r3.u64 = dev_ea;
      ctx.r4.u64 = start;
      ctx.r5.u64 = cache_ea + 6640u + start * 16u;
      ctx.r6.u64 = count;
      ctx.r7.u64 = mask;
      if (!n_8839B840(ctx, base)) [[unlikely]] {
        ::__imp__sub_8839B840(ctx, base);
      }
    }
  }

  detail::St32(cp + 2516u, 0u);
  detail::St32(cp + 2520u, 256u);
  detail::St32(cp + 2524u, 0u);
  detail::St32(cp + 2528u, 256u);
  detail::CardRange(base, cache_ea + 2516u, 16u);
  return true;
}

// -----------------------------------------------------------------------------
// 4 & 5. sub_889DA738 (SphereInFrustum) & sub_881CB6F0 (1.221% - TransformVec3 + SphereInFrustum)
// -----------------------------------------------------------------------------
namespace frustum_detail {

[[gnu::always_inline]] inline uint32_t SphereInFrustum(const uint8_t* cam, float px, float py,
                                                       float pz, float rad) {
  if (cam[544u] == 0u) {
    // Perspective frustum (bit-exact translation of sub_889DA738 L13..L100)
    const float near_d = lzx_detail::LdF32P(cam + 192u);
    if ((rad - pz) < near_d) return 0u;
    const float far_d = lzx_detail::LdF32P(cam + 196u);
    if ((-pz - rad) > far_d) return 0u;

    const float az = std::fabs(pz);
    const float ax = std::fabs(px);
    const float ay = std::fabs(py);
    const float c224 = lzx_detail::LdF32P(cam + 224u);
    const float c232 = lzx_detail::LdF32P(cam + 232u);
    const float c236 = lzx_detail::LdF32P(cam + 236u);
    const float c244 = lzx_detail::LdF32P(cam + 244u);

    const float r_scaled = c224 * rad;
    const float lim_y = c236 * az;
    // Optional micro-object screen-area culling (tdu2_min_screen_size; 0.0 = stock off).
    // Only culls distant (>25m) tiny perspective spheres whose projected screen height is < min_ss
    // (e.g. 0.0065 => <4.7 px at 720p), cutting invisible distant draw calls without visible pop-in.
    const float min_ss = gfx::GetMinScreenSize();
    if (min_ss > 0.0f && az > 25.0f && rad > 0.0f && rad < min_ss * lim_y) return 0u;
    const float x_scaled = ax * c224;
    const float lim_x = c232 * az;
    const float dy = ay - lim_y;
    const float dx = std::fma(c244, x_scaled, -lim_x);

    if (x_scaled < lim_y && ay < lim_y) {
      if (dy <= rad) return 2u;
      if (std::fabs(dx) <= r_scaled) return 2u;
      return 1u;
    }
    if (dx > r_scaled) return 0u;
    if (dy > rad) return 0u;
    return 2u;
  } else {
    // Ortho frustum (bit-exact translation of sub_889DA738 L101..L167, const 0.5f @ 0x880E4970)
    const float hx = lzx_detail::LdF32P(cam + 212u) * 0.5f;
    const float hy = lzx_detail::LdF32P(cam + 216u) * 0.5f;
    const float x_hi = px + rad;
    const float x_lo = px - rad;
    const float y_hi = py + rad;
    const float y_lo = py - rad;
    if (x_hi < -hx || y_hi < -hy || x_lo > hx || y_lo > hy) return 0u;
    if (x_hi > hx || y_hi > hy || x_lo < -hx || y_lo < -hy) return 2u;
    return 1u;
  }
}

}  // namespace frustum_detail

inline bool n_889DA738(PPCContext& ctx, uint8_t* base) {
  const uint32_t cam_ea = ctx.r3.u32;
  const uint32_t pt_ea = ctx.r4.u32;
  if (cam_ea == 0u || pt_ea == 0u) return false;
  if (!detail::Straight(cam_ea, 552u) || !detail::Straight(pt_ea, 16u)) return false;
  const uint8_t* pt = detail::Raw(base, pt_ea);
  const float rad = float(ctx.f1.f64);
  ctx.r3.u64 = frustum_detail::SphereInFrustum(detail::Raw(base, cam_ea), lzx_detail::LdF32P(pt + 0u),
                                               lzx_detail::LdF32P(pt + 4u), lzx_detail::LdF32P(pt + 8u), rad);
  return true;
}

inline bool n_881CB6F0(PPCContext& ctx, uint8_t* base) {
  const uint32_t obj_ea = ctx.r3.u32;
  const uint32_t pt_ea = ctx.r4.u32;
  if (obj_ea == 0u || pt_ea == 0u) return false;
  if (!detail::Straight(obj_ea, 704u) || !detail::Straight(pt_ea, 12u)) return false;

  const uint8_t* const obj = detail::Raw(base, obj_ea);
  const uint8_t* const pt = detail::Raw(base, pt_ea);
  const float x = lzx_detail::LdF32P(pt + 0u);
  const float y = lzx_detail::LdF32P(pt + 4u);
  const float z = lzx_detail::LdF32P(pt + 8u);
  const uint8_t* const m = obj + 16u;

#if defined(__aarch64__)
  const auto load_row = [](const uint8_t* p) -> float32x4_t {
    uint8x16_t raw = vld1q_u8(p);
    return vreinterpretq_f32_u8(vrev32q_u8(raw));
  };
  float32x4_t r0 = load_row(m + 0u);
  float32x4_t r1 = load_row(m + 16u);
  float32x4_t r2 = load_row(m + 32u);
  float32x4_t r3 = load_row(m + 48u);
  float32x4_t acc = vmulq_n_f32(r0, x);
  acc = vfmaq_n_f32(acc, r1, y);
  acc = vfmaq_n_f32(acc, r2, z);
  acc = vaddq_f32(acc, r3);
  const float tx = vgetq_lane_f32(acc, 0);
  const float ty = vgetq_lane_f32(acc, 1);
  const float tz = vgetq_lane_f32(acc, 2);
#else
  const float tx = lzx_detail::LdF32P(m + 0u) * x + lzx_detail::LdF32P(m + 16u) * y +
                   lzx_detail::LdF32P(m + 32u) * z + lzx_detail::LdF32P(m + 48u);
  const float ty = lzx_detail::LdF32P(m + 4u) * x + lzx_detail::LdF32P(m + 20u) * y +
                   lzx_detail::LdF32P(m + 36u) * z + lzx_detail::LdF32P(m + 52u);
  const float tz = lzx_detail::LdF32P(m + 8u) * x + lzx_detail::LdF32P(m + 24u) * y +
                   lzx_detail::LdF32P(m + 40u) * z + lzx_detail::LdF32P(m + 56u);
#endif

  const float rad = float(ctx.f1.f64);
  ctx.r3.u64 = frustum_detail::SphereInFrustum(obj + 144u, tx, ty, tz, rad);
  return true;
}

// -----------------------------------------------------------------------------
// 6. sub_889CD3F8 (7.255% - #3 HOTTEST FUNCTION IN TDU2!):
//    Eden edRender Command Buffer Dispatcher.
//    Replaces 50,000+ indirect PPCFuncMappings lookups/frame with a direct ARM64 jump-table switch!
// -----------------------------------------------------------------------------
inline bool n_889CD3F8(PPCContext& ctx, uint8_t* base) {
  const uint32_t buf_ea = ctx.r3.u32;
  if (buf_ea == 0u || !detail::Straight(buf_ea, 16u)) return false;

  uint8_t* const buf = detail::Raw(base, buf_ea);
  const uint32_t start_ea = detail::Ld32(buf + 0u);
  const uint32_t end_ea = detail::Ld32(buf + 8u);
  if (end_ea == start_ea) return true;

  // Timer start: vtable[3] on global timer object @ 0x890296A0
  constexpr uint32_t kTimerObj = 0x890296A0u;
  uint8_t* const timer_p = detail::Raw(base, kTimerObj);
  const uint32_t timer_vt = detail::Ld32(timer_p + 0u);
  const uint64_t timer_freq = detail::Ld64(timer_p + 16u);
  const uint32_t timer_fn = detail::Ld32(detail::Raw(base, timer_vt + 12u));

  const uint32_t saved_r1 = ctx.r1.u32;
  ctx.r1.u32 = saved_r1 - 192u;

  ctx.r3.u64 = kTimerObj;
  REX_CALL_INDIRECT_FUNC(timer_fn);
  const uint64_t t_start = ctx.r3.u64;

  // Record command buffer byte count & sentinel 32767
  const uint32_t end_now = detail::Ld32(buf + 8u);
  const uint32_t start_now = detail::Ld32(buf + 0u);
  detail::St32(detail::Raw(base, 0x890731B4u), end_now - start_now);  // 0x89070000 + 12724
  detail::St16(detail::Raw(base, end_now), 32767u);
  detail::CardRange(base, 0x890731B4u, 4u);
  detail::CardRange(base, end_now, 2u);

  uint8_t* const cnt_p = detail::Raw(base, 0x890731BCu);  // +12732
  uint32_t cnt_v = detail::Ld32(cnt_p);
  if (cnt_v != 0u) {
    detail::St32(cnt_p, cnt_v - 1u);
    detail::CardRange(base, 0x890731BCu, 4u);
  }
  detail::St32(detail::Raw(base, 0x890731B0u), 0u);  // +12720
  detail::CardRange(base, 0x890731B0u, 4u);

  ::__imp__sub_889BBFB0(ctx, base);

  uint32_t cur = detail::Ld32(buf + 0u);
  const uint32_t lim = detail::Ld32(buf + 8u);
  const uint32_t d3d_dev = detail::Ld32(detail::Raw(base, 0x89363F20u + 60u));
  uint8_t* const jump_override_p = detail::Raw(base, 0x8907336Cu);  // 0x89070000 + 13164

  if (cur != lim && detail::Ld16(detail::Raw(base, cur)) != 32767u) {
    uint32_t jump_override = detail::Ld32(jump_override_p);
    do {
      const uint8_t* const cmd_p = detail::Raw(base, cur);
      const uint16_t op = detail::Ld16(cmd_p + 0u);
      const uint16_t sz = detail::Ld16(cmd_p + 2u);

      ctx.r3.u64 = cur;
      ctx.r4.u64 = d3d_dev;
      bool dispatched = true;
      switch (op) {
        case 0:  ::__imp__sub_889BD330(ctx, base); break;
        case 1:  ::__imp__sub_889BB628(ctx, base); break;
        case 2:  ::__imp__sub_889BB5F0(ctx, base); break;
        case 3:  ::__imp__sub_889BB5B8(ctx, base); break;
        case 4:  ::__imp__sub_889BB598(ctx, base); break;
        case 5:  ::__imp__sub_889BB560(ctx, base); break;
        case 6:  ::__imp__sub_889BB528(ctx, base); break;
        case 7:  ::__imp__sub_889BC838(ctx, base); break;
        case 8:  ::__imp__sub_889BC7A0(ctx, base); break;
        case 9:  ::__imp__sub_889BCB10(ctx, base); break;
        case 10: ::__imp__sub_889BD1D0(ctx, base); break;
        case 11: ::__imp__sub_889BCAF0(ctx, base); break;
        case 12: ::__imp__sub_889BCAD0(ctx, base); break;
        case 13: ::__imp__sub_889BD548(ctx, base); break;
        case 14: ::__imp__sub_889BC040(ctx, base); break;
        case 15: ::__imp__sub_889BB908(ctx, base); break;
        case 16: ::__imp__sub_889BB8D8(ctx, base); break;
        case 17: ::__imp__sub_889BC750(ctx, base); break;
        case 18: ::__imp__sub_889BD378(ctx, base); break;
        case 19: ::__imp__sub_889BC8D0(ctx, base); break;
        case 20: ::__imp__sub_889BD360(ctx, base); break;
        case 21: ::__imp__sub_889BD3D8(ctx, base); break;
        case 22: ::__imp__sub_889BB738(ctx, base); break;
        case 23: ::__imp__sub_889BB730(ctx, base); break;
        case 24: ::__imp__sub_889BD5A0(ctx, base); break;
        case 25: ::__imp__sub_889BD030(ctx, base); break;
        case 26: ::__imp__sub_889BE0F8(ctx, base); break;
        case 27: ::__imp__sub_889BD350(ctx, base); break;
        case 28: ::__imp__sub_889BB878(ctx, base); break;
        case 29: ::__imp__sub_889BC700(ctx, base); break;
        case 30: ::__imp__sub_889BD348(ctx, base); break;
        case 31: ::__imp__sub_889BD558(ctx, base); break;
        case 32: ::__imp__sub_889BB840(ctx, base); break;
        case 33: ::__imp__sub_889BD490(ctx, base); break;
        case 34: ::__imp__sub_889BBDC8(ctx, base); break;
        case 35: ::__imp__sub_889BCF08(ctx, base); break;
        case 36: ::__imp__sub_889BC520(ctx, base); break;
        case 37: ::__imp__sub_889BB758(ctx, base); break;
        case 38: ::__imp__sub_889BB880(ctx, base); break;
        case 39: ::__imp__sub_889BBD70(ctx, base); break;
        case 40: ::__imp__sub_889BC4D8(ctx, base); break;
        case 41: ::__imp__sub_889BC058(ctx, base); break;
        case 42: ::__imp__sub_889BD270(ctx, base); break;
        case 43: ::__imp__sub_889BDCF8(ctx, base); break;
        case 44: ::__imp__sub_889BD1E8(ctx, base); break;
        case 45: ::__imp__sub_889BCB68(ctx, base); break;
        case 46: ::__imp__sub_889BB950(ctx, base); break;
        case 47: ::__imp__sub_889BB460(ctx, base); break;
        case 48: ::__imp__sub_889BB4C8(ctx, base); break;
        case 49: ::__imp__sub_889BB1B0(ctx, base); break;
        case 50: ::__imp__sub_889BC618(ctx, base); break;
        case 51: ::__imp__sub_889BD468(ctx, base); break;
        case 52: ::__imp__sub_889BB698(ctx, base); break;
        case 53: ::__imp__sub_889BDC20(ctx, base); break;
        case 54: ::__imp__sub_889BDC08(ctx, base); break;
        case 55: ::__imp__sub_889BDD80(ctx, base); break;
        case 56: ::__imp__sub_889BE018(ctx, base); break;
        case 57: ::__imp__sub_889BE270(ctx, base); break;
        case 58: ::__imp__sub_889BDD60(ctx, base); break;
        case 60: ::__imp__sub_889BDFF8(ctx, base); break;
        case 61: ::__imp__sub_889BDED0(ctx, base); break;
        case 62: ::__imp__sub_889BE110(ctx, base); break;
        case 63: ::__imp__sub_889BDAC8(ctx, base); break;
        case 66: ::__imp__sub_889BE7B0(ctx, base); break;
        case 67: ::__imp__sub_889BD610(ctx, base); break;
        case 68: ::__imp__sub_889BD600(ctx, base); break;
        case 69: ::__imp__sub_889BDAF8(ctx, base); break;
        case 70: ::__imp__sub_889BDC80(ctx, base); break;
        case 71: ::__imp__sub_889BDC38(ctx, base); break;
        case 72: ::__imp__sub_889BDE58(ctx, base); break;
        case 73: ::__imp__sub_889BD8D8(ctx, base); break;
        case 74: ::__imp__sub_889BD958(ctx, base); break;
        case 75: ::__imp__sub_889BDDD8(ctx, base); break;
        default: {
          const uint32_t fn_ea = detail::Ld32(detail::Raw(base, 0x880B6A00u + uint32_t(op) * 4u));
          if (fn_ea != 0u) {
            REX_CALL_INDIRECT_FUNC(fn_ea);
          } else {
            dispatched = false;
          }
          break;
        }
      }
      if (dispatched) {
        jump_override = detail::Ld32(jump_override_p);
      }
      cur += sz;
      if (jump_override != 0u) cur = jump_override;
    } while (cur != lim);
  }

  // Epilogue (exact match of loc_889CD508..loc_889CD584)
  const uint32_t end_fin = detail::Ld32(buf + 8u);
  detail::St16(detail::Raw(base, end_fin), 32767u);
  const uint32_t start_fin = detail::Ld32(buf + 0u);
  detail::St32(buf + 8u, start_fin);
  detail::CardRange(base, end_fin, 2u);
  detail::CardRange(base, buf_ea + 8u, 4u);

  ::__imp__sub_889CD350(ctx, base);

  const uint32_t dev_wrap = detail::Ld32(detail::Raw(base, 0x89363F20u + 60u));
  const uint32_t d3d_inner = detail::Ld32(detail::Raw(base, dev_wrap + 16u));
  std::atomic_thread_fence(std::memory_order_seq_cst);
  detail::St32(detail::Raw(base, d3d_inner + 10888u), 0u);
  detail::CardRange(base, d3d_inner + 10888u, 4u);

  ctx.r3.u64 = 0x89364C58u;  // 0x89360000 + 19432 + 112
  ::__imp__RtlLeaveCriticalSection(ctx, base);

  const uint32_t timer_vt2 = detail::Ld32(timer_p + 0u);
  const uint32_t timer_fn2 = detail::Ld32(detail::Raw(base, timer_vt2 + 12u));
  ctx.r3.u64 = kTimerObj;
  REX_CALL_INDIRECT_FUNC(timer_fn2);
  const uint64_t t_end = ctx.r3.u64;

  const float elapsed_ms = (float(double(t_end - t_start)) / float(double(timer_freq))) * 1000.0f;
  uint32_t ms_bits;
  std::memcpy(&ms_bits, &elapsed_ms, 4);
  detail::St32(detail::Raw(base, 0x890731B8u), ms_bits);  // +12728
  detail::CardRange(base, 0x890731B8u, 4u);

  ctx.r1.u32 = saved_r1;
  return true;
}

}  // namespace tdu2::natives
