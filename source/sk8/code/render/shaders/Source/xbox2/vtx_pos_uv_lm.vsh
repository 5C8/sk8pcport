#include "environment_defines.h"

VS_OUT_N_UV_LM_POS main( VS_IN_N_UV_LM In )
{
	VS_OUT_N_UV_LM_POS Out;
	
	half4 N		= half4( In.vNormal, 0.0f );	
	half4 P		= half4( In.Pos, 1.0 );
	
	Out.vNormal = N;
	Out.vPos	= P;
	Out.Pos		= mul (P , matVP );
	//texture
	Out.UV.xy = In.UV;
	Out.UV.zw = In.LM;
	
	Out.Fog      = ComputeFogFactor(P, mul(P,matV));
	return Out;
}