#include "environment_defines.h"

VS_OUT_UV_NORMAL_TANGENT_BINORMAL main( VS_IN_TBN_UV_LM In )
{
	VS_OUT_UV_NORMAL_TANGENT_BINORMAL Out;

	float4 P = float4( In.Pos, 1.0);
	
	Out.vNormal		= GetNormal(In.vTangent,In.vBinormal);
	Out.vBinormal	= In.vBinormal.xyz;
	Out.vTangent	= In.vTangent.xyz;
	Out.vPos		= In.Pos.xyz;
	Out.Pos			= mul (P , matVP );
	// offset decal
	Out.Pos.z -= 0.0001*Out.Pos.z;
	//texture
	Out.UV.xy = In.UV;
	Out.UV.zw = In.LM;
	Out.Fog      = ComputeFogFactor(P , mul(P,matV));
	return Out;
}
