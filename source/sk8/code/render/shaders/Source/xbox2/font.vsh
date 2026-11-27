float4x4	matVP				: register(c0); 
float4x4	matWorld;//			: register(c4); 

struct VS_IN
{
	float3 Pos		: POSITION;
	float2 UV		: TEXCOORD0;
};

struct VS_OUT
{
	float4 Pos		: POSITION;
	float2 UV		: TEXCOORD0;
};

VS_OUT main( VS_IN In )
{
	VS_OUT Out;
	float4 pos = mul ( float4( In.Pos.xyz, 1.0f ), matWorld );
	Out.Pos = mul ( pos, matVP );
	Out.UV = In.UV;
	return Out;
}
