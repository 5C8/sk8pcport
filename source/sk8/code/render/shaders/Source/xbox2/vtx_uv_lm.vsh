#include "environment_defines.h"


VS_OUT_UV_LM main( VS_IN_UV_LM In )
{
	VS_OUT_UV_LM Out;
	

	//position
	half4 P = mul ( half4( In.Pos, 1.0 ), matWorld );
	Out.Pos = mul (P , matVP );
	
	//texture
	Out.UV.xy = In.UV;
	Out.UV.zw = In.LM;

	Out.Fog      = ComputeFogFactor(P, mul(P,matV));;

	return Out;
}
