#include "environment_defines.h"


VS_OUT_P_UV_NOSHADOW main( VS_IN_N_UV_LM In )
{
	VS_OUT_P_UV_NOSHADOW Out;

	//normal
	half4 N = mul( half4( In.vNormal, 0.0f ), matWorld );
	N = normalize( N );
	
	//position
	half4 P = mul ( half4( In.Pos, 1.0 ), matWorld );
	Out.Pos = mul (P , matVP );

	//texture
	Out.UV.xy = In.UV;
	Out.UV.zw = In.LM;

	Out.vPos = P.xyz;
	Out.Pos.z += 0.01;

	Out.Fog      = ComputeFogFactor(P, mul(P,matV));

	return Out;
}
