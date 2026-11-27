// final_pass.hlsl: the renderengine PC present pass (docs/design_render_pc.md 4.5). The render-size back
// buffer is scaled into the window's swap-chain image (the letterbox is the viewport) and every channel
// goes through the 256-entry gamma ramp the game sets with D3DDevice::SetGammaRamp.
//
//   VS_MAIN : full-screen triangle from SV_VertexID (no vertex input)
//   PS_MAIN : t0 = back buffer, t1 = 256x1 R16G16B16A16_UNORM ramp, s0 = linear clamp sampler
//
// Vulkan: set 0 binding 0 = b0, set 1 bindings 0 / 1 = t0 / t1, binding 32 = s0.

struct VsOut
{
    float4 pos : SV_Position;
    float2 uv : TEXCOORD0;
};

#ifdef VS_MAIN
VsOut main(uint id : SV_VertexID)
{
    VsOut o;
    const float2 uv = float2((id << 1) & 2, id & 2);
    o.pos = float4(uv * float2(2, -2) + float2(-1, 1), 0, 1);
    o.uv = uv;
    return o;
}
#endif

#ifdef PS_MAIN
cbuffer FinalPass : register(b0)
{
    float4 params;  // x: 1 = apply the gamma ramp
};
Texture2D sourceTex : register(t0);
Texture2D rampTex : register(t1);
SamplerState linearClamp : register(s0);

float RampOf(float v, uint channel)
{
    // Entry i of the ramp is the output for input i / 255: sample texel centres between entries.
    const float u = (saturate(v) * 255.0 + 0.5) / 256.0;
    return rampTex.SampleLevel(linearClamp, float2(u, 0.5), 0)[channel];
}

float4 main(VsOut i) : SV_Target
{
    float4 c = sourceTex.SampleLevel(linearClamp, i.uv, 0);
    if (params.x > 0.5)
    {
        c.r = RampOf(c.r, 0);
        c.g = RampOf(c.g, 1);
        c.b = RampOf(c.b, 2);
    }
    return float4(c.rgb, 1);
}
#endif

// DEPTHBYTES_PS: the Xbox view of a D24S8 depth / stencil surface as A8R8G8B8 colour bytes (design 4.4: a
// texture aliased onto the depth texture's memory). Several post-FX programs sample that alias and rebuild
// depth from the bytes (depth = hi * 255/2^8 + mid * 255/2^16 + lo * 255/2^24) and read the stencil byte:
// sampled as x = mid, y = lo, z = stencil, w = hi. Written into an RGBA8 texture that is bound in the alias's
// place. t0 = depth (depth aspect), t1 = stencil (stencil aspect: D3D12 .g, Vulkan .r).
#if defined(DEPTHBYTES_PS) || defined(DEPTHBYTES_MS_PS)
// DEPTHBYTES_MS_PS: the same from a multisampled depth / stencil surface, sample 0 (the Xbox resolve takes
// one sample of depth and stencil; D3D12's depth resolve has no stencil plane).
#ifdef DEPTHBYTES_MS_PS
Texture2DMS<float> depthTex : register(t0);
Texture2DMS<uint2> stencilTex : register(t1);
#define RE_LOAD(t, p) (t).Load((p), 0)
#else
Texture2D<float> depthTex : register(t0);
Texture2D<uint2> stencilTex : register(t1);
#define RE_LOAD(t, p) (t).Load(int3((p), 0))
#endif

float4 main(VsOut i) : SV_Target
{
    const int2 p = int2(i.pos.xy);
    const uint v = (uint)round(saturate(RE_LOAD(depthTex, p)) * 16777215.0);
    const uint2 s2 = RE_LOAD(stencilTex, p);
    const uint s = (s2.x | s2.y) & 255u;
    return float4((v >> 8) & 255u, v & 255u, s, v >> 16) / 255.0;
}
#endif
