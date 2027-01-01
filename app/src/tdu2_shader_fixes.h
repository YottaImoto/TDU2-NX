// tdu2-nx: corrections to the text of the sun's shadow pass's shaders (the screen's shadow mask), the grass's and the motion blur's, made when a shader's
// GLSL is unpacked (banjo_renut_deko3d.cpp). tools/screen_zoom_nro/shaders.py reads this file for the released NRO.
#pragma once
#include <cstddef>
#include <cstdint>
#include <string>
#include <string_view>

namespace tdu2::shader_fixes {

// The vertex shaders give the pixel shaders half the pixel's position, whose fraction moves the four shadow map samples
// over a 2x2 pattern; the materials then read the mask between four texels, which averages the pattern away. The position
// is of a 1280x720 frame: at another height the pattern beats against the pixels, in blocks of 14 at a zoom of 1.075. So:
// the frame's own pixels, and a little more, which keeps the fractions off 0 and 0.5, where rounding would choose. At 1x
// the factor is exactly 1. The scale: the zoom's (gpu/screen_zoom.h ShaderWord), else the target's.
constexpr char kPattern[] = " * g_UboVertex.v[60u].zw;";
constexpr char kPatternScaled[] =
    " * g_UboVertex.v[60u].zw * (((g_UboShared.v[84u].w & 32768u) != 0u ? float(g_UboShared.v[84u].w & 32767u) / 720.0"
    " : uintBitsToFloat(g_UboShared.v[83u].z)) * 1.0009765625 - 0.0009765625);";

// The pixel shaders read the depth at the pixel's corner, the limit of four texels, where the host takes the one up and
// left: a surface's right and lower neighbours got its shadow, a lit outline two pixels wide on shaded ground. At the
// pixel's centre it is the pixel's own, at every scale.
constexpr char kCorner[] = "uintBitsToFloat(g_UboShared.v[83u].z)))) - vec2(0.5)) - vec2(";
constexpr char kCentre[] = "uintBitsToFloat(g_UboShared.v[83u].z)))) - vec2(0.0)) - vec2(";

constexpr char kMapA[] = "vec4 _197 = texture(dk_tex_b0, DK_IN_in_var_TEXCOORD4.xy);";
constexpr char kMapASoft[] =
    "vec4 _197 = vec4(dk_sun(DK_IN_in_var_TEXCOORD4.xy, DK_IN_in_var_TEXCOORD4.z));";
constexpr char kMapB[] = "vec4 _268 = texture(dk_tex_b0, DK_IN_in_var_TEXCOORD3.xy);";
constexpr char kMapBSoft[] =
    "vec4 _268 = vec4(dk_sun(DK_IN_in_var_TEXCOORD3.xy, DK_IN_in_var_TEXCOORD3.z));";
constexpr char kOwnTest[] = "((_838.x * _838.y) * DK_IN_in_var_TEXCOORD5.w)";
constexpr char kOwnTestSoft[] = "((_197.x * _268.x) * DK_IN_in_var_TEXCOORD5.w)";

// The motion blur reads the picture at two points a step from the pixel, ahead and behind, and its loop read the same two
// at each of its three turns. The step is a sixth of the move (its constants: 1/384 where the move's own scale is 1/64),
// made for six points: the turns now take one, two and three steps, the same number of reads. A point past the picture's
// edge took the edge's own row, the same for every line of a fast vertical move: it is folded back into the picture.
constexpr char kBlurTurns[] = "_403 = 0; _403 < 3;";
constexpr char kBlurTurnsFromOne[] = "_403 = 1; _403 < 4;";
constexpr char kBlurAhead[] = "(_408 + (-_384.xy)).xy);";
constexpr char kBlurAheadSpread[] = "1.0 - abs(1.0 - abs(_408 - _384.xy * _403)));";
constexpr char kBlurBehind[] = "(_408 + _384.xy).xy);";
constexpr char kBlurBehindSpread[] = "1.0 - abs(1.0 - abs(_408 + _384.xy * _403)));";

// The near grass tests the sun's four shadow maps itself, in one image made of them (one over the other), one texel of
// each. The vertex shader holds a blade outside a map at the map's edge, so whatever crossed that edge (a car leaving the
// map) shaded every tuft beyond it: the shade now fades out over the map's last texels, and outside there is none. Inside,
// the test is the game's own.
constexpr char kMain[] = "void main()\n{";
constexpr char kMainSun[] =
    "float dk_sun(vec2 p, float z)\n{\n"
    "    vec2 s = vec2(textureSize(dk_tex_b0, 0));\n"
    "    float m = texture(dk_tex_b0, p).x * 0.5 + 0.5;\n"
    "    vec2 e = vec2(p.x, fract(p.y * 4.0));\n"
    "    e = min(e, 1.0 - e) * vec2(s.x, s.y * 0.25);\n"
    "    return z > m && g_UboPixel.v[255u].w > m ? 1.0 - clamp(min(e.x, e.y) * 0.25 - 0.25, 0.0, 1.0) : 1.0;\n}\n"
    "void main()\n{";

// The far trees' leaves (VS 3395D03598389C96): half a mip level further, they shimmer less.
constexpr char kLeaves[] = "texture(dk_tex_b1, DK_IN_in_var_TEXCOORD2.xy)";
constexpr char kLeavesSoft[] = "texture(dk_tex_b1, DK_IN_in_var_TEXCOORD2.xy, 0.5)";

struct Fix {
  uint64_t shader;
  const char *from, *to;
};
constexpr Fix kFixes[] = {
    {0xF0A8402F34C989BB, kPattern, kPatternScaled},
    {0x9BDA877EAF7B0F37, kPattern, kPatternScaled},
    {0x36370B9DC6C395CC, kPattern, kPatternScaled},
    {0x88F1982545BB915D, kPattern, kPatternScaled},
    {0x132B074402E74477, kCorner, kCentre},
    {0x9C08AA9836B88428, kCorner, kCentre},
    {0xD12DF53D1284183A, kCorner, kCentre},
    {0x865DFD6F63D71374, kCorner, kCentre},
    {0x9B65C1A135B36B16, kCorner, kCentre},
    {0xC82986929BAF4894, kCorner, kCentre},
    {0xD3C053D4E8F32823, kCorner, kCentre},
    {0x7B0B2A1A684C0CEE, kMain, kMainSun},
    {0x7B0B2A1A684C0CEE, kMapA, kMapASoft},
    {0x7B0B2A1A684C0CEE, kMapB, kMapBSoft},
    {0x7B0B2A1A684C0CEE, kOwnTest, kOwnTestSoft},
    {0x5DD5B7D0361E6ED6, kLeaves, kLeavesSoft},
    {0x34407FA6068D8DE8, kBlurTurns, kBlurTurnsFromOne},
    {0x34407FA6068D8DE8, kBlurAhead, kBlurAheadSpread},
    {0x34407FA6068D8DE8, kBlurBehind, kBlurBehindSpread},
};

inline void Apply(uint64_t shader, std::string &glsl) {
  for (const Fix &fix : kFixes)
    if (fix.shader == shader) {
      const size_t at = glsl.find(fix.from);
      if (at != std::string::npos)
        glsl.replace(at, std::string_view(fix.from).size(), fix.to);
    }
}

}  // namespace tdu2::shader_fixes
