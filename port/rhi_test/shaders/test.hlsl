// rhi_test shaders. One source, one variant per -D define, entry point main.
//
// The binding plan is a small copy of the renderengine plan (design 5.3):
//   b0 vertex  : the vertex stage's float register block
//   b0 pixel   : the pixel stage's float register block
//   t0-t3 / s0-s3 pixel : texture and sampler tables
// "The float cbuffer is the register file": cN is byte offset 16 * N.

#if defined(VS_MAIN)

cbuffer RE_C : register(b0)
{
    float4 c_pixelToNdc : packoffset(c0);  // scale.xy, offset.xy
    float4 c_depth      : packoffset(c1);  // x = z written to SV_Position
};

struct VSIn
{
    float2 pos   : POSITION;   // target pixels
    float2 uv    : TEXCOORD0;
    float4 color : COLOR0;
};

struct VSOut
{
    float4 pos   : SV_Position;
    float2 uv    : TEXCOORD0;
    float4 color : COLOR0;
};

VSOut main(VSIn i)
{
    VSOut o;
    o.pos = float4(i.pos * c_pixelToNdc.xy + c_pixelToNdc.zw, c_depth.x, 1.0);
    o.uv = i.uv;
    o.color = i.color;
    return o;
}

#else

cbuffer RE_C : register(b0)
{
    float4 c_tint  : packoffset(c0);
    float4 c_param : packoffset(c1);  // cube: direction; 3D: w; stencil: texture size
    // A high register: the block is uploaded up to the highest one used.
    float4 c_add   : packoffset(c40);
};

struct PSIn
{
    float4 pos   : SV_Position;
    float2 uv    : TEXCOORD0;
    float4 color : COLOR0;
};

SamplerState s0 : register(s0);
SamplerState s1 : register(s1);

#if defined(PS_COLOR)

float4 main(PSIn i) : SV_Target
{
    return i.color * c_tint + c_add;
}

#elif defined(PS_TEX2D)

Texture2D t0 : register(t0);
Texture2D t1 : register(t1);

float4 main(PSIn i) : SV_Target
{
    // t1 / s1 are declared and multiplied in so that an unbound table slot
    // would show: the test binds a white texture there.
    return t0.Sample(s0, i.uv) * t1.Sample(s1, i.uv) * i.color * c_tint + c_add;
}

#elif defined(PS_CUBE)

TextureCube t0 : register(t0);

float4 main(PSIn i) : SV_Target
{
    return t0.Sample(s0, c_param.xyz) * c_tint;
}

#elif defined(PS_TEX3D)

Texture3D t0 : register(t0);

float4 main(PSIn i) : SV_Target
{
    return t0.Sample(s0, float3(i.uv, c_param.x)) * c_tint;
}

#elif defined(PS_DEPTH)

Texture2D<float> t0 : register(t0);

float4 main(PSIn i) : SV_Target
{
    float d = t0.Sample(s0, i.uv).r;
    return float4(d, d, d, 1.0);
}

#elif defined(PS_STENCIL)

Texture2D<uint> t0 : register(t0);

float4 main(PSIn i) : SV_Target
{
    uint s = t0.Load(int3(i.uv * c_param.xy, 0)).r;
    float v = float(s) / 255.0;
    return float4(v, v, v, 1.0);
}

#endif

#endif
