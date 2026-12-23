#pragma once
// Twenty-one stuffs of the famous buildings from afar, printed by tools/landmarks/stuffs.py: the root of the colour and the share the paint of the
// building has in it; roughness and metal; metres one picture of examples/world/landmarks covers. The order is STUFFS of tools/landmarks/kit.py.
namespace genesis::world {
inline constexpr int kStuffs=21;
inline constexpr const char* kStuffGlsl=R"(
const vec4 stuffLook[21]=vec4[21](vec4(0.672,0.659,0.644,0.768),vec4(0.693,0.687,0.677,0.928),vec4(0.660,0.662,0.661,0.942),vec4(0.690,0.690,0.690,0.990),vec4(0.665,0.665,0.664,0.990),vec4(0.709,0.708,0.707,0.987),vec4(0.703,0.703,0.703,0.997),vec4(0.708,0.710,0.709,0.998),vec4(0.661,0.661,0.661,0.846),vec4(0.685,0.684,0.683,0.981),vec4(0.795,0.754,0.677,0.011),vec4(0.652,0.649,0.643,0.899),vec4(0.714,0.714,0.714,0.992),vec4(0.717,0.714,0.712,0.991),vec4(0.682,0.682,0.682,0.992),vec4(0.681,0.682,0.682,0.992),vec4(0.699,0.699,0.699,0.992),vec4(0.701,0.701,0.701,0.991),vec4(0.443,0.408,0.351,0.221),vec4(0.450,0.436,0.411,0.251),vec4(0.490,0.372,0.309,0.303));
const vec2 stuffMore[21]=vec2[21](vec2(0.812,0.012),vec2(0.820,0.008),vec2(0.755,0.010),vec2(0.424,0.005),vec2(0.484,0.003),vec2(0.244,0.005),vec2(0.261,0.997),vec2(0.550,0.079),vec2(0.169,0.002),vec2(0.459,0.005),vec2(0.840,0.011),vec2(0.839,0.011),vec2(0.780,0.008),vec2(0.621,0.148),vec2(0.852,0.008),vec2(0.830,0.009),vec2(0.860,0.008),vec2(0.799,0.009),vec2(0.880,0.010),vec2(0.704,0.004),vec2(0.860,0.003));
const float stuffSize[21]=float[21](2.240,3.000,2.880,2.000,2.400,1.440,1.000,2.400,1.200,1.600,1.000,3.200,1.600,2.000,3.600,2.400,2.240,3.720,2.400,4.800,2.400);
)";
} // namespace genesis::world
