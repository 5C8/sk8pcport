#include "environment_defines.h"


VS_OUT_DECAL_TBN main( VS_IN_DECAL_TBN In )
{
	VS_OUT_DECAL_TBN Out;
	float4 P = float4( In.Pos, 1.0 );
	
	Out.vNormal		= GetNormal( In.vTangent,In.vBinormal);
	Out.vBinormal	= In.vBinormal;
	Out.vTangent	= In.vTangent;
	Out.vPos		= P;
	Out.Fog			= ComputeFogFactor(P, mul(P, matV));
	Out.Pos			= mul (P , matVP );
	
	//texture
	Out.UV.xy		= In.UV0;
	Out.UV.zw		= In.LM;
	Out.DecalUV.xy	= In.UV1;

	return Out;
}
