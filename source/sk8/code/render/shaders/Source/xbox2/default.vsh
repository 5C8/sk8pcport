#include "environment_defines.h"


VS_OUT_UV_NORMAL_TANGENT_BINORMAL main( VS_IN_N In )
{
	VS_OUT_UV_NORMAL_TANGENT_BINORMAL Out;
	
	//normal
	half4 N = mul( half4( In.vNormal, 0.0f ), matWorld );
	N = normalize( N );
	Out.vNormal = N;
	Out.vBinormal = half3(1, 0, 0);
	Out.vTangent = half3(1, 0, 0);
	Out.vPos = half3(0, 0 ,0);
	Out.UV = half4(0, 0, 0 ,0);
	//position
	half4 P = mul ( half4( In.Pos, 1.0 ), matWorld );
	Out.Pos = mul (P , matVP );

	Out.Fog      = ComputeFogFactor(P, mul(P,matV));

	return Out;
}
