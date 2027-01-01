/**
 * @file    gpu/screen_zoom.h
 * @brief   tdu2-nx: the screen zoom's arithmetic (tdu2_screen_zoom, _x, _y).
 *
 * The zoom is an overscan, not an upscale. The game's whole frame (3D, HUD, menus) is drawn at zoom times the display's
 * height, natively, by the render scale every target, viewport, scissor and shader already follows; the scan-out then
 * shows a display-sized window of it, one texel for each output pixel, and the rest is cropped. Nothing is resampled.
 *
 * Free of the renderer's types: tools/screen_zoom_nro compiles this same header for the released NRO.
 */
#pragma once

namespace renut::gpu::screen_zoom {

constexpr double kMaxZoom = 1.25;

// Written so that a NaN is off.
constexpr bool Active(double zoom) { return zoom > 1.0; }

// The frame's height in lines for a display of 'display_lines' (720 or 1080): the multiple of 9 nearest to
// zoom * display_lines, as every 16:9 size the game uses is then whole host pixels (surfaces.cpp ScaleHeightForLines).
// At 720 a step is 0.0125: 1.07 gives 774 lines, a 1376x774 frame, 1.075x. display_lines itself with the zoom off.
constexpr int FrameLines(double zoom, int display_lines) {
  if (!Active(zoom))
    return display_lines;
  if (zoom > kMaxZoom)
    zoom = kMaxZoom;
  return int(zoom * double(display_lines) / 9.0 + 0.5) * 9;
}

// Where the display's window starts in the frame on one axis, in texels: centred, less 'shift' output pixels (positive
// moves the picture right or down), kept inside the frame so that no empty edge shows. A whole number, for the 1:1 copy.
constexpr int WindowStart(int frame, int display, double shift) {
  const int margin = frame - display;
  const int centre = margin / 2;
  if (!(shift > double(-margin)))  // a NaN too
    shift = shift != shift ? 0.0 : double(-margin);
  if (shift > double(margin))
    shift = double(margin);
  const int start = centre - int(shift < 0.0 ? shift - 0.5 : shift + 0.5);
  return start < 0 ? 0 : start > margin ? margin : start;
}

// Whether a frame is an overscanned one for this display: larger on both axes and of the display's shape. The first frame
// after a change, a frame capture (its output is the frame's own size) and a frame of another shape are not.
constexpr bool Overscanned(int frame_w, int frame_h, int display_w, int display_h) {
  return frame_w > display_w && frame_h > display_h &&
         (long long)frame_w * display_h == (long long)frame_h * display_w;
}

// The part of the frame worth drawing, in texels: the display's window and kVisibleMargin around it, which the filters of
// the passes after the scene read (tdu2_zoom_skip_border). The rest is cropped by the scan-out.
constexpr int kVisibleMargin = 16;
struct Window {
  int left, top, right, bottom;
};
constexpr Window VisibleWindow(int frame_w, int frame_h, int display_w, int display_h, double x, double y) {
  const int left = WindowStart(frame_w, display_w, x) - kVisibleMargin;
  const int top = WindowStart(frame_h, display_h, y) - kVisibleMargin;
  const int right = left + display_w + 2 * kVisibleMargin, bottom = top + display_h + 2 * kVisibleMargin;
  return {left < 0 ? 0 : left, top < 0 ? 0 : top, right > frame_w ? frame_w : right, bottom > frame_h ? frame_h : bottom};
}

// How far from the frame's middle that part goes on one axis, as a share of the half frame, on its farther side (the same
// for either sign of the axis): 1 for the whole frame. The game's test of what the camera sees (tdu2_hot_natives2.h) stops
// there too, so that what is only in the border is not prepared.
constexpr float VisibleReach(int frame, int display, double shift) {
  int start = WindowStart(frame, display, shift) - kVisibleMargin;
  const int after = frame - display - 2 * kVisibleMargin - start;
  if (after < start)
    start = after;
  return start <= 0 ? 1.0f : 1.0f - 2.0f * float(start) / float(frame);
}

// The viewports are kept by their inputs, the scale's ratio among them (render_scale.h Ratio), not by the settings above.
// So the ratio is written as an equal fraction, both terms times this: one number for each window and switch, which makes
// every kept viewport again when one changes. Kept small, as the readbacks' shader multiplies a pixel by it in 32 bits.
constexpr unsigned RatioTerm(int start_x, int start_y, bool skip_border) {
  return 1u + (skip_border ? 1u : 0u) + 2u * ((unsigned(start_x) + 97u * unsigned(start_y)) % 5351u);
}

// tdu2-nx (tdu2_zoom_own_shaders off): the zoomed frame drawn by the shaders built for 1x. They come with the port, built
// for each state (render/draw.cpp SasrtPlainFetchMask bit 31, pipeline_list.bin); at another scale every draw had the
// general ones, much longer, until the console had built its own. A pixel shader uses the scale in two ways only: the
// pixel's position over the size of a texture of the screen, which is the same point whether both are in guest pixels or in
// the frame's, and the 64x64 pattern of a fade, which then has the frame's pixels. So the shaders are told 1x: the target's
// scale (SharedConstants::resolution_scale) and the textures' (their words' bits 26-28). This word is not 0 then, and
// takes the internal heights' place (v[84].w, which only those codes read): the frame's lines in both halves, bit 15 set,
// for the shaders that need the true scale (tdu2_shader_fixes.h).
constexpr unsigned ShaderWord(int frame_lines) { return unsigned(frame_lines) * 0x10001u | 0x8000u; }
// Whether a render scale (render_scale.h's code) is one the zoom's frame has.
constexpr bool FrameScale(unsigned code) { return code == 4 || code == 6; }

}  // namespace renut::gpu::screen_zoom
