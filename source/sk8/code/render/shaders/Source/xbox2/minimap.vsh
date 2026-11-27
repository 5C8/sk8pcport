float4x4	matVP				: register(c0); 

struct VS_IN
{
	float3 Pos		: POSITION;
	float2 UV		: TEXCOORD0;
};

struct VS_OUT
{
	float4 Pos		: POSITION;
	float2 UV		: TEXCOORD0; 
	float2 ScreenPos: TEXCOORD1;
};

VS_OUT main( VS_IN In )
{
	VS_OUT Out;
	Out.Pos = mul ( half4( In.Pos.xyz, 1.0f ), matVP );
	Out.ScreenPos = In.Pos.xy;
	Out.UV = In.UV;
	return Out;
}
