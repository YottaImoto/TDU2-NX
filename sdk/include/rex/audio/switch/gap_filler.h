/**
 * @file        rex/audio/switch/gap_filler.h
 * @brief       tdu2-nx: the holes in the sound, when the game is late with it, filled with what was just playing
 *
 * A frame the game did not deliver in time was played as silence: the sound stopped and started again at once, which is
 * heard as a crack. The last period of the sound is repeated in its place, softer each time and gone after 64 ms, and the
 * sound that comes back is blended with it. Free of the SDK's types: tools/screen_zoom_nro compiles this same header.
 */
#pragma once

namespace rex::audio::nx {

struct GapFiller {
  static constexpr int kBlock = 256, kBuffer = 1024;               // samples of a guest frame, of an output buffer
  static constexpr int kMatch = 96, kMinLag = 240, kMaxLag = 880;  // the samples compared, and how far back (5-18 ms)
  static constexpr int kBlend = 128, kJoin = 32, kMaxBlocks = 12, kAudible = 200;

  const short *last;  // the buffer filled before: stays as it was until its next turn
  int lag;            // the period repeated
  int filled;         // blocks filled so far in this hole; 0: sound; -1: silence left as it is

  // One output buffer: kBuffer samples, left and right.
  void Run(short *now) {
    for (int at = 0; at < kBuffer; at += kBlock) {
      short *s = now + 2 * at;
      bool silent = true;
      for (int i = 0; silent && i < 2 * kBlock; ++i)
        silent = s[i] == 0;
      if (!silent) {
        for (int i = 0; filled != 0 && i < 2 * kBlend; ++i) {
          const int in = i / 2, tail = filled > 0 ? Echo(now, 2 * at + i) : 0;
          s[i] = short((s[i] * in + tail * (kBlend - in)) / kBlend);
        }
        filled = 0;
        continue;
      }
      int step[2] = {0, 0};
      if (filled == 0) {
        lag = last && last != now ? Period(now, at) : 0;
        filled = lag ? 1 : -1;
        for (int c = 0; lag && c < 2; ++c)
          step[c] = Sample(now, 2 * at - 2 + c) - Echo(now, 2 * at - 2 + c);
      }
      if (filled < 0)
        continue;
      for (int i = 0; i < 2 * kBlock; ++i) {
        const int in = i / 2;
        int v = Echo(now, 2 * at + i);
        if (in < kJoin)
          v += step[i & 1] * (kJoin - in) / kJoin;
        if (filled == kMaxBlocks)
          v = v * (kBlock - in) / kBlock;
        s[i] = short(v < -32768 ? -32768 : v > 32767 ? 32767 : v);
      }
      filled = filled == kMaxBlocks ? -1 : filled + 1;
    }
    last = now;
  }

 private:
  int Sample(const short *now, int i) const { return i < 0 ? last[2 * kBuffer + i] : now[i]; }
  int Echo(const short *now, int i) const { return Sample(now, i - 2 * lag) * (256 - lag / 11) / 256; }

  // How far back the sound was most like the samples just before 'at'; 0 when it had all but died away.
  int Period(const short *now, int at) const {
    int mono[kMatch + kMaxLag];
    constexpr int kCount = kMatch + kMaxLag;
    for (int i = 0; i < kCount; ++i) {
      const int from = 2 * (at - kCount + i);
      mono[i] = Sample(now, from) + Sample(now, from + 1);
    }
    int peak = 0;
    for (int i = kMaxLag; i < kCount; ++i)
      peak = mono[i] > peak ? mono[i] : -mono[i] > peak ? -mono[i] : peak;
    if (peak < kAudible)
      return 0;
    int best = 0;
    unsigned least = ~0u;
    for (int back = kMinLag; back <= kMaxLag; ++back) {
      unsigned sum = 0;
      for (int i = kMaxLag; i < kCount; ++i) {
        const int d = mono[i] - mono[i - back];
        sum += unsigned(d < 0 ? -d : d);
      }
      if (sum < least) {
        least = sum;
        best = back;
      }
    }
    return best;
  }
};

}  // namespace rex::audio::nx
