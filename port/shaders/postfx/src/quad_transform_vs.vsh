// Hand-written from the disassembly of the Xbox 360 microcode array (port/shaders/postfx/disasm).
// D3D9 dialect: goes through port/shaders/tools/prep_shader.py with the original CTAB as the register map.

struct VS_IN
{
    float3 Pos : POSITION;
    float2 UV  : TEXCOORD0;
};
struct VS_OUT
{
    float4 Pos : POSITION;
    float2 UV  : TEXCOORD0;
};
float4 posScale;
float4 posTrans;
float4 uvTrans;
float4 uvScale;
VS_OUT main(VS_IN In)
{
    VS_OUT Out;
    Out.Pos = float4(In.Pos, 1.0) * posScale + posTrans;
    Out.UV = In.UV * uvScale.xy + uvTrans.xy;
    return Out;
}
