#include "environment_defines.h"
struct VS_IN0 
{
	float3 Pos				: POSITION;
	float2 UV0				: TEXCOORD0; //map
	float2 UV1				: TEXCOORD1; //decal
};

struct VS_OUT0
{
	float4 Pos				: POSITION;
	float2 UV				: TEXCOORD0;
	float2 Fog				: TEXCOORD1;
};

float4 vViewDir;

VS_OUT0 main( VS_IN0 In )
{
	VS_OUT0 Out;
	
	//position
	half4 P = half4(In.Pos, 1.0);
	P.x = In.Pos.x - (In.UV0.x - 0.5);
	P.z = In.Pos.z - (In.UV0.y - 0.5);
		
	half4x4 matVI = transpose(matV);
	P.xyz = P.xyz + In.UV1.x * (In.UV0.x - 0.5) * matVI[0].xyz - In.UV1.y * (In.UV0.y - 0.5) * matVI[1].xyz;

	half4 P1 = P;
	P1.xyz = P.xyz - In.UV1.x/4 * matVI[2].xyz;
	
	Out.Pos = mul (P , matVP );
	half4 newpos = mul (P1 , matVP);
	Out.Pos.z = min(Out.Pos.z, (newpos.z /newpos.w) * Out.Pos.w);  

	//texture
	Out.UV = In.UV0;
	Out.Fog      = ComputeFogFactor(P, mul(P,matV));

	return Out;
}
