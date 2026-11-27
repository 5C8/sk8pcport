#include "environment_defines.h"

VS_OUT_N_UV_LM_POS main( VS_IN_N_UV_LM In )
{
	VS_OUT_N_UV_LM_POS Out;

	//normal
	half4 N = mul( half4( In.vNormal, 0.0f ), matWorld );
	N = normalize( N );
	
	//position
	half4 P = mul ( half4( In.Pos, 1.0 ), matWorld );
	Out.vPos = P;
	Out.Pos = mul (P , matVP );

	// offset decal
	Out.Pos.z -= 0.0001*Out.Pos.z;

	Out.vNormal = N;
	
	//texture
	Out.UV.xy = In.UV;
	Out.UV.zw = In.LM;
	Out.Fog      = ComputeFogFactor(P, mul(P,matV));
	
	return Out;
}