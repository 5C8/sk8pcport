#include "environment_defines.h"

VS_OUT_DECAL main( VS_IN_DECAL In )
{
	VS_OUT_DECAL Out;
	
	//position
	half4 P = half4( In.Pos, 1.0 );
	Out.Pos = mul (P , matVP );
	Out.vPos = P.xyz;
	//texture
	Out.UV.xy = In.UV0;
	Out.UV.zw = In.LM;
	Out.DecalUV = In.UV1;


	Out.Fog      = ComputeFogFactor(P, mul(P,matV));

	return Out;
}
