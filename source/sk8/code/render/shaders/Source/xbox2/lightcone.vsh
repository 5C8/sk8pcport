#include "environment_defines.h"

struct VS_IN0 
{
	float3 Pos				: POSITION;
	float2 UV				: TEXCOORD0; //map
};


VS_OUT_UV main( VS_IN0 In )
{
	VS_OUT_UV Out;
	half4x4 matVI = transpose(matV);
	
	//half3 vViewDir = -normalize(matVI[2].xyz);
	//half4x4 matWorldInverse = transpose(matWorld);
	//vViewDir = normalize(mul(half4(vViewDir, 0), matWorldInverse).xyz);
	half3 vViewDir = normalize(mul(matWorld, matVI[2]));
	half3 xdir = normalize(half3(vViewDir.z, 0, -vViewDir.x));
	half3 ydir = half3(0, 1, 0);
	half3 zdir = normalize(half3(vViewDir.x, 0, vViewDir.z));

	half4x4 rotMat = half4x4(half4(xdir, 0), half4(ydir, 0), half4(zdir, 0), half4(0, 0, 0, 1));
	half4x4 matRW = mul(rotMat, matWorld);
	//position
	half4 P = mul(half4(In.Pos, 1.0), matRW);

	Out.Pos = mul (P , matVP );
	Out.Color = half4(1, 1, 1 ,1);
	
	//texture
	Out.UV = In.UV;

	Out.Fog      = ComputeFogFactor(P, mul(P,matV));
	
	return Out;
}
