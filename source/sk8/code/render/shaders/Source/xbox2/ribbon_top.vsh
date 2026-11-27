#include "environment_defines.h"


struct VS_IN_N_UV2
{
	float3 Pos				: POSITION;
	float3 vNormal			: NORMAL;
	float2 UV0				: TEXCOORD0; //map
	float2 UV1				: TEXCOORD1; // decal
};
struct VS_OUT0
{
	float4 Pos				: POSITION;
	float4 Color			: COLOR;
	float4 UV01				: TEXCOORD0;
	float2 Fog				: TEXCOORD1;
};
float4 color2d;
float4 scale_factor;

VS_OUT0 main( VS_IN_N_UV2 In )
{
	VS_OUT0 Out;
	
	half4 P = mul(half4((In.Pos*scale_factor.x), 1.0), matWorld);
	
	Out.Pos = mul (P , matVP );
	Out.Color = color2d;
	
	//texture
	Out.UV01.xy = In.UV0;
	Out.UV01.zw = In.UV1;
	Out.Fog      = ComputeFogFactor(P, mul(P,matV));;	
	return Out;
}
