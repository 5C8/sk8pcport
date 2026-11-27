// re_prelude.hlsl: included first by every shader the prep tool generates.
// Binding plan: port/renderengine_pc/include/re_pc_shader_blob.h and docs/design_render_pc.md 5.3.
//
//   b0            float registers of the stage (cbuffer RE_C, declared by the generated file, packoffset = register)
//   b1            RePcSystemConstants (cbuffer RE_System below)
//   b2            RE_Unmapped: uniforms the Xbox CTAB does not list. Never bound; the build rejects shaders that read it.
//   tN / sN       texture / sampler N of the stage; space1 = samplers the CTAB does not list (never bound)
//
// Vulkan (-D RE_SPIRV):  set 0: binding 0 = VS RE_C, 1 = PS RE_C, 2 = RE_System
//                        set 1 (PS) / set 2 (VS): binding N = texture N, binding 32 + N = sampler N
//                        set 3: unmapped (must not survive in a compiled module)
//                        VS input i = location i; interpolants: TEXCOORDn = location n, COLOR0 = 9, COLOR1 = 10
#ifndef RE_PRELUDE_HLSL
#define RE_PRELUDE_HLSL

#if !defined(RE_STAGE_VS) && !defined(RE_STAGE_PS)
#error RE_STAGE_VS or RE_STAGE_PS must be defined
#endif

#ifdef RE_SPIRV
#  ifdef RE_STAGE_VS
#    define RE_BIND_C       [[vk::binding(0, 0)]]
#    define RE_TEXSET       2
#  else
#    define RE_BIND_C       [[vk::binding(1, 0)]]
#    define RE_TEXSET       1
#  endif
#  define RE_BIND_SYS       [[vk::binding(2, 0)]]
#  define RE_BIND_TEX(n)    [[vk::binding(n, RE_TEXSET)]]
#  define RE_BIND_SAMP(n)   [[vk::binding(32 + n, RE_TEXSET)]]
#  define RE_BIND_UNMAPPED  [[vk::binding(0, 3)]]
#  define RE_BIND_UTEX(n)   [[vk::binding(8 + n, 3)]]
#  define RE_BIND_USAMP(n)  [[vk::binding(40 + n, 3)]]
#  define RE_LOC(n)         [[vk::location(n)]]
#else
#  define RE_BIND_C
#  define RE_BIND_SYS
#  define RE_BIND_TEX(n)
#  define RE_BIND_SAMP(n)
#  define RE_BIND_UNMAPPED
#  define RE_BIND_UTEX(n)
#  define RE_BIND_USAMP(n)
#  define RE_LOC(n)
#endif

// = RePcSystemConstants (400 bytes)
RE_BIND_SYS cbuffer RE_System : register(b1)
{
    float4 re_ndcScale;      // xy: scale applied to clip xy
    float4 re_ndcOffset;     // xy: offset in NDC units, multiplied by w
    float4 re_alphaTest;     // x: reference 0..1, y: function (Xbox D3DCMPFUNC 0..7, 7 = always = off),
                             // z: samples of the bound target when > 1, else 0 (re_alpha_coverage)
    uint4  re_fetch[4];      // fetchCode[16]: VertexFormat code of the element feeding VS input i
    uint4  re_boolBits[2];   // bool registers b0..b255
    int4   re_intRegs[16];   // int registers i0..i15
};
#define RE_FETCH(i) (re_fetch[(i) >> 2][(i) & 3])
#define RE_BOOL(k)  (((re_boolBits[(k) >> 7][((k) >> 5) & 3] >> ((k) & 31)) & 1u) != 0u)

// Canonical interpolant block. Every vertex shader writes all of it, every pixel shader declares all of it, so the
// stages link by semantic as they did on D3D9 / Xbox whatever struct each source used.
struct RE_INTERP
{
    float4 pos : SV_Position;
    RE_LOC(0)  float4 t0 : TEXCOORD0;
    RE_LOC(1)  float4 t1 : TEXCOORD1;
    RE_LOC(2)  float4 t2 : TEXCOORD2;
    RE_LOC(3)  float4 t3 : TEXCOORD3;
    RE_LOC(4)  float4 t4 : TEXCOORD4;
    RE_LOC(5)  float4 t5 : TEXCOORD5;
    RE_LOC(6)  float4 t6 : TEXCOORD6;
    RE_LOC(7)  float4 t7 : TEXCOORD7;
    RE_LOC(8)  float4 t8 : TEXCOORD8;
    RE_LOC(9)  float4 c0 : COLOR0;
    RE_LOC(10) float4 c1 : COLOR1;
};

// ---------------------------------------------------------------------------------------------- texture helpers
float4 re_tex2Dlod(Texture2D<float4> t, SamplerState s, float4 uv)  { return t.SampleLevel(s, uv.xy, uv.w); }
float4 re_tex3lod(TextureCube<float4> t, SamplerState s, float4 uv) { return t.SampleLevel(s, uv.xyz, uv.w); }
float4 re_tex3lod(Texture3D<float4> t, SamplerState s, float4 uv)   { return t.SampleLevel(s, uv.xyz, uv.w); }
#ifdef RE_STAGE_PS
#  define RE_SAMPLE(t, s, uv)   (t).Sample(s, uv)
#  define RE_TEXLOD(t, s, uv)   (t).CalculateLevelOfDetailUnclamped(s, uv)
float4 re_tex2Dbias(Texture2D<float4> t, SamplerState s, float4 uv) { return t.SampleBias(s, uv.xy, uv.w); }
float4 re_tex3bias(TextureCube<float4> t, SamplerState s, float4 uv) { return t.SampleBias(s, uv.xyz, uv.w); }
float4 re_tex3bias(Texture3D<float4> t, SamplerState s, float4 uv)   { return t.SampleBias(s, uv.xyz, uv.w); }
#else
// A vertex shader has no derivatives: implicit-LOD fetches read mip 0 (the shared headers carry pixel-only
// helper functions into vertex shaders; they are dead code there but must still compile).
#  define RE_SAMPLE(t, s, uv)   (t).SampleLevel(s, uv, 0)
#  define RE_TEXLOD(t, s, uv)   (0.0)
float4 re_tex2Dbias(Texture2D<float4> t, SamplerState s, float4 uv) { return t.SampleLevel(s, uv.xy, 0); }
float4 re_tex3bias(TextureCube<float4> t, SamplerState s, float4 uv) { return t.SampleLevel(s, uv.xyz, 0); }
float4 re_tex3bias(Texture3D<float4> t, SamplerState s, float4 uv)   { return t.SampleLevel(s, uv.xyz, 0); }
#endif
float4 re_tex2Dproj(Texture2D<float4> t, SamplerState s, float4 uv) { return RE_SAMPLE(t, s, uv.xy / uv.w); }

// Xenos `tfetch2D dst, uv, s, OffsetX = a, OffsetY = b`: the offsets are in texels (fractions allowed).
float4 re_tfetch2D_ofs(Texture2D<float4> t, SamplerState s, float2 uv, float2 texels)
{
    float w, h;
    t.GetDimensions(w, h);
    return RE_SAMPLE(t, s, uv + texels / float2(w, h));
}

#ifdef RE_STAGE_PS
// Alpha test (a render state on Xbox). re_alphaTest.y is the Xbox D3DCMPFUNC: 0 never, 1 less, 2 equal,
// 3 lessequal, 4 greater, 5 notequal, 6 greaterequal, 7 always.
void re_alpha_test(float a)
{
    uint f = (uint)re_alphaTest.y;
    if (f != 7u)
    {
        float r = re_alphaTest.x;
        bool pass = (f == 1u) ? (a < r) : (f == 2u) ? (a == r) : (f == 3u) ? (a <= r) : (f == 4u) ? (a > r)
                  : (f == 5u) ? (a != r) : (f == 6u) ? (a >= r) : false;
        if (!pass)
            discard;
    }
}

// The alpha test with MSAA on (PC; docs/video_settings.md "MSAA"). re_alphaTest.z = the bound target's sample count
// when it is above 1, else 0. With MSAA the test runs at every sample instead of once per pixel: the alpha at a
// sample is the pixel's alpha moved along its screen gradient to the sample's position (a + ddx(a) * dx + ddy(a) *
// dy), so the cut-out's edge (where the alpha crosses the reference) gets the same sub-pixel coverage a triangle
// edge gets, and the result is a coverage mask (SV_Coverage) rather than a whole-pixel discard. Away from the edge
// every sample passes or fails like the pixel's own test, so a cut-out stays as opaque and as dense as with MSAA
// off (unlike alpha to coverage from the raw alpha, which made foliage see-through). The colour (alpha included)
// is written as before. MSAA off (z = 0) is exactly re_alpha_test; alpha test off gives all samples.
#ifdef RE_SPIRV
// Vulkan's standard sample locations (= D3D's standard patterns), in 1/16 pixel from the centre.
static const int2 re_samplePos2[2] = { int2(4, 4), int2(-4, -4) };
static const int2 re_samplePos4[4] = { int2(-2, -6), int2(6, -2), int2(-6, 2), int2(2, 6) };
static const int2 re_samplePos8[8] = { int2(1, -3), int2(-1, 3), int2(5, 1), int2(-3, -5), int2(-5, 5), int2(-7, -1),
                                       int2(3, 7), int2(7, -7) };
static const int2 re_samplePos16[16] = { int2(1, 1), int2(-1, -3), int2(-3, 2), int2(4, -1), int2(-5, -2), int2(2, 5),
                                         int2(5, 3), int2(3, -5), int2(-2, 6), int2(0, -7), int2(-4, -6), int2(-6, 4),
                                         int2(-8, 0), int2(7, -4), int2(6, 7), int2(-7, -8) };
float2 re_sample_pos(uint s, uint i)
{
    int2 p = (s == 2u) ? re_samplePos2[i & 1u] : (s == 4u) ? re_samplePos4[i & 3u] : (s == 8u) ? re_samplePos8[i & 7u]
           : re_samplePos16[i & 15u];
    return (float2)p / 16.0;
}
#else
float2 re_sample_pos(uint s, uint i) { return GetRenderTargetSamplePosition((int)i); }
#endif

bool re_alpha_pass(uint f, float a, float r)
{
    return (f == 1u) ? (a < r) : (f == 2u) ? (a == r) : (f == 3u) ? (a <= r) : (f == 4u) ? (a > r)
         : (f == 5u) ? (a != r) : (f == 6u) ? (a >= r) : (f == 7u);
}

uint re_alpha_coverage(float a)
{
    const float2 g = float2(ddx_fine(a), ddy_fine(a));   // before any branch: derivatives need the whole quad
    const uint f = (uint)re_alphaTest.y;
    const uint s = (uint)re_alphaTest.z;
    if (f == 7u)
        return 0xFFFFFFFFu;
    if (s <= 1u)
    {
        re_alpha_test(a);
        return 0xFFFFFFFFu;
    }
    const float r = re_alphaTest.x;
    uint mask = 0u;
    for (uint i = 0u; i < min(s, 16u); ++i)
    {
        if (re_alpha_pass(f, a + dot(g, re_sample_pos(s, i)), r))
            mask |= 1u << i;
    }
    if (mask == 0u)
        discard;
    return mask;
}
#endif

// ------------------------------------------------------------------------------------------- vertex fetch decode
#ifdef RE_STAGE_VS
float4 re_int_to_float(uint4 u, uint4 bits, bool isSigned, bool isInteger)
{
    uint4 sh = 32u - bits;
    float4 f;
    if (isSigned)
    {
        int4 s = ((int4)(u << sh)) >> (int4)sh;                      // sign extend
        f = (float4)s;
        if (!isInteger)
            f = max(f / (float4)((1u << (bits - 1u)) - 1u), -1.0);
    }
    else
    {
        f = (float4)u;
        if (!isInteger)
            f = f / (float4)(0xFFFFFFFFu >> sh);
    }
    return f;
}

// The Xenos vertex fetch: `v` is the element read with the raw unsigned integer format of its width
// (design 2.3 table, "raw IA format"), `code` its VertexFormat value.
//   bits 0-5 GPUVERTEXFORMAT, 8 signed, 9 integer (else normalized), 10-21 swizzle (3 bits per component:
//   0-3 = x y z w, 4 = 0, 5 = 1).  code 0 = element missing from the vertex descriptor -> (0, 0, 0, 1).
float4 re_decode(uint4 v, uint code)
{
    if (code == 0u)
        return float4(0, 0, 0, 1);
    uint fmt = code & 63u;
    bool sgn = ((code >> 8) & 1u) != 0u;
    bool integer = ((code >> 9) & 1u) != 0u;
    float4 f = float4(0, 0, 0, 0);
    switch (fmt)
    {
    case 36u: case 37u: case 57u: case 38u:          // 32_FLOAT, 32_32_FLOAT, 32_32_32_FLOAT, 32_32_32_32_FLOAT
        f = asfloat(v);
        break;
    case 31u: case 32u:                              // 16_16_FLOAT, 16_16_16_16_FLOAT
        f = f16tof32(v);
        break;
    case 33u: case 34u: case 35u:                    // 32, 32_32, 32_32_32_32
        f = re_int_to_float(v, uint4(32, 32, 32, 32), sgn, integer);
        break;
    case 6u:                                         // 8_8_8_8
        f = re_int_to_float(v, uint4(8, 8, 8, 8), sgn, integer);
        break;
    case 25u: case 26u:                              // 16_16, 16_16_16_16
        f = re_int_to_float(v, uint4(16, 16, 16, 16), sgn, integer);
        break;
    case 7u:                                         // 2_10_10_10: x bits 0-9, y 10-19, z 20-29, w 30-31
        f = re_int_to_float(uint4(v.x & 0x3FFu, (v.x >> 10) & 0x3FFu, (v.x >> 20) & 0x3FFu, v.x >> 30),
                            uint4(10, 10, 10, 2), sgn, integer);
        break;
    case 16u:                                        // 10_11_11 (HEND3): x bits 0-10, y 11-21, z 22-31
        f = re_int_to_float(uint4(v.x & 0x7FFu, (v.x >> 11) & 0x7FFu, v.x >> 22, 0u),
                            uint4(11, 11, 10, 32), sgn, integer);
        break;
    case 17u:                                        // 11_11_10 (DHEN3): x bits 0-9, y 10-20, z 21-31
        f = re_int_to_float(uint4(v.x & 0x3FFu, (v.x >> 10) & 0x7FFu, v.x >> 21, 0u),
                            uint4(10, 11, 11, 32), sgn, integer);
        break;
    default:
        break;
    }
    float c[6] = { f.x, f.y, f.z, f.w, 0.0, 1.0 };
    uint sw = code >> 10;
    return float4(c[min(sw & 7u, 5u)], c[min((sw >> 3) & 7u, 5u)], c[min((sw >> 6) & 7u, 5u)], c[min((sw >> 9) & 7u, 5u)]);
}
#endif

// ---------------------------------------------------------------------------------------------- Xbox math (materials)
// RE_XBOX_MATH (build_shaders.py: every material shader, compiled from the game's HLSL source; not the post-FX
// programs, which are re-authored from the microcode with their own guards): the intrinsics as the Xbox 360 shader
// compiler built them, D3D9 style. It takes the absolute value of the operand of the square root, reciprocal square
// root and logarithm instructions (retail objects: `sqrt r0.x = abs(r0.x)`, `rsq r9.y = abs(r0.y)`,
// `log r13.x = abs(r1.w)`; pow is exp(y * log|x|)), so sqrt(-x) is sqrt(x) where dxc returns NaN, and a vector of
// length 0 normalises to 0 (rsq(0) = inf, and the Xenos multiply gives 0 * inf = 0) where dxc gives NaN. The hair
// shaders' anisotropic highlight (ward_anisotropic1) divides by sqrt(dot(N, L) * dot(N, E)), negative wherever light
// and eye are on different sides of a hair card: on PC those pixels were NaN and drew black.
#ifdef RE_XBOX_MATH
float re_xbox_rsq0(float d) { return d > 0.0 ? rsqrt(d) : 0.0; }
#  define sqrt(x)      sqrt(abs(x))
#  define rsqrt(x)     rsqrt(abs(x))
#  define log(x)       log(abs(x))
#  define log2(x)      log2(abs(x))
#  define log10(x)     log10(abs(x))
#  define pow(x, y)    pow(abs(x), y)
#  define normalize(v) ((v) * re_xbox_rsq0(dot((v), (v))))
#endif

#endif // RE_PRELUDE_HLSL
