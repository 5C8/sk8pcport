#include "environment_defines.h"

VS_OUT_DECAL2_TBN main( VS_IN_DECAL2_TBN In )
{
	VS_OUT_DECAL2_TBN Out;
	half4 P = half4( In.Pos, 1.0 );
	
	Out.vNormal		= GetNormal( In.vTangent,In.vBinormal);
	Out.vBinormal	= In.vBinormal;
	Out.vTangent	= In.vTangent;
	Out.vPos		= P;
	Out.Fog			= ComputeFogFactor(P, mul(P, matV));
	Out.Pos			= mul (P , matVP );

	//texture
	Out.UV.xy = In.UV0;
	Out.UV.zw = In.LM;
	Out.DecalUV.xy = In.UV1;
	Out.DecalUV.zw = In.UV2;
	
	return Out;
}

