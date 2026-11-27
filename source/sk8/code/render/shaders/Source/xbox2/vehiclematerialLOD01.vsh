#include "character_defines.h"
#include "skining_impl.h"

VS_OUT_UV_NORMAL_TANGENT_BINORMAL main( VS_IN_TBN_UV_BONE In )
{
	VS_OUT_UV_NORMAL_TANGENT_BINORMAL Out;
	// I would think this version wouldn't work.. the data is int, but I'm bringing it in as a half....??  Auto conversion ??? I dunt get it
	half4x3	skinMatrix = GetSkinMatrix_Single(In.BoneIndices.w);
	
	//position
	half4 P = half4( mul ( half4( In.Pos, 1.0 ), skinMatrix ), 1.0 );
	half3 N = mul( In.vNormal, skinMatrix );
	
	Out.vBinormal = float3(1, 0, 0);
	Out.vTangent = float3(0, 0, 1);
	Out.vNormal = N;
	Out.vPos = P;
	//position
	Out.Pos = mul (P , matVP );
	
	//texture
	Out.UV = half4(In.UV.xy,0.0f,0.0f);


	Out.Fog      = ComputeFogFactor(P, mul(P,matV));

	return Out;
}
