#include "environment_defines.h"

struct VS_OUT_WATER
{
	float4 Pos				: POSITION;
	float4 UV				: TEXCOORD0;
	float3 vNormal			: TEXCOORD1;
	float3 vTangent			: TEXCOORD2;
	float3 vBinormal		: TEXCOORD3;
	float3 vPos				: TEXCOORD4;
	float2 Fog			: TEXCOORD5;

};


VS_OUT_WATER main( VS_IN_TBN_UV_LM In )
{
	VS_OUT_WATER Out;
	
	//binormal
	half4 B = mul( half4( In.vBinormal, 0.0f ), matWorld );	
	//tangent
	half4 T = mul( half4( In.vTangent, 0.0f ), matWorld );	
	//position
	half4 P = mul ( half4( In.Pos, 1.0 ), matWorld );
	
	Out.vPos = P.xyz;
	Out.vNormal = GetNormal(T, B);
	Out.vTangent = T.xyz;
	Out.vBinormal = B.xyz;
		
	Out.Pos = mul (P , matVP );
	
	//texture
	Out.UV.xy = In.UV;
	Out.UV.zw = In.LM;
		
	Out.Fog      = ComputeFogFactor(P, mul(P,matV));

	return Out;
}
