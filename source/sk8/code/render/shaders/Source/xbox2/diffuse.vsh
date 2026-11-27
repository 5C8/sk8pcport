#include "environment_defines.h"


VS_OUT_UV main( VS_IN_N_UV In )
{
	VS_OUT_UV Out;

	//normal
	half4 N = mul( half4( In.vNormal, 0.0f ), matWorld );
	N = normalize( N );
	
	//position
	half4 P = mul ( half4( In.Pos, 1.0 ), matWorld );
	Out.Pos = mul (P , matVP );
	Out.Color = dot(vLightDir, N);
	//texture
	Out.UV = In.UV;


	Out.Fog      = ComputeFogFactor(P, mul(P,matV));

	return Out;
}
