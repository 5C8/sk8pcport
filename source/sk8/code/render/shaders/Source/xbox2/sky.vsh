#include "environment_defines.h"


VS_OUT_UV_P_NOSHADOW main( VS_IN_UV In )
{
	VS_OUT_UV_P_NOSHADOW Out;

	
	//position
	half4 P = mul ( half4( In.Pos, 1.0 ), matWorld );
	Out.Pos = mul (P , matVP );	
	//texture
	Out.UV = In.UV;
	Out.Fog      = ComputeFogFactor(P, mul(P,matV));
	Out.vPos     = In.Pos;;

	return Out;
}
