#include "environment_defines.h"

VS_OUT_DECAL2 main( VS_IN_DECAL2 In )
{
	VS_OUT_DECAL2 Out;

	//position
	half4 P = half4( In.Pos, 1.0 );
	Out.Pos = mul (P , matVP );
	Out.vPos = P.xyz;
	//texture
	Out.UV.xy = In.UV0;
	Out.UV.zw = In.LM;
	Out.DecalUV.xy = In.UV1;
	Out.DecalUV.zw = In.UV2;

	Out.Fog      = ComputeFogFactor(P, mul(P,matV));

	return Out;
}
