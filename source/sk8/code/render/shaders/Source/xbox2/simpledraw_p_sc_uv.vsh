float4x4	matVP			: register(c0);
float4x4	matWorld		: register(c4);
float4		ConstantColour	: register(c8);

struct VS_IN
{
	float4 Pos		: POSITION;
	float2 UV		: TEXCOORD0;
};

struct VS_OUT
{
	float4 Pos		: POSITION;
	float4 Colour	: COLOR;
	float2 UV		: TEXCOORD0;
};

VS_OUT main( VS_IN In )
{
	VS_OUT Out;		
	float4 P = mul ( In.Pos, matWorld);	
	Out.Pos = mul ( P, matVP );
	Out.Colour = ConstantColour;	
	Out.UV = In.UV;
	return Out;
}