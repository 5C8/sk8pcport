#include "environment_defines.h"

VS_OUT_UV_LM_POS main( VS_IN_UV_LM In )
{
	VS_OUT_UV_LM_POS Out;
	
	half4 P		= half4( In.Pos, 1.0 );
	
	Out.vPos	= P;
	Out.Pos		= mul (P , matVP );
	//texture
	Out.UV.xy = In.UV;
	Out.UV.zw = In.LM;

	Out.Fog      = ComputeFogFactor(P, mul(P,matV));
	return Out;
}