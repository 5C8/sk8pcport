#include "character_defines.h"
#include "skining_impl.h"

float4 vLightsStatus[2];

bool LightStateLookup(half2 lookUpUV)
{
	const int lookUpColorArrayIndex	 = floor(lookUpUV.y * 2.0f); // This is the number of half arrays passed to the shader
	const int lookUpColorVectorIndex = floor(lookUpUV.x * 4.0f);
	
	half stateVal = vLightsStatus[lookUpColorArrayIndex][lookUpColorVectorIndex];
	
	return (stateVal > 1.0f);
}

VS_OUT_UV_NORMAL_TANGENT_BINORMAL main( VS_IN_TBN_UV3_BONE In )
{
	VS_OUT_UV_NORMAL_TANGENT_BINORMAL Out;
	
	// the first bone index is actually on "w" component instead of "x" the BoneIndex
	half4x3	skinMatrix = GetSkinMatrix_Single(In.BoneIndices.w);
	
	//position
	half4 P = half4( mul ( half4( In.Pos, 1.0 ), skinMatrix ), 1.0 );
	half3 B = mul( In.vBinormal, skinMatrix );
	half3 T = mul( In.vTangent, skinMatrix );
	half3 N = mul( In.vNormal, skinMatrix );
	
	Out.vBinormal = B;
	Out.vTangent = T;
	Out.vNormal = GetNormal(T, B);
	Out.vPos = P.xyz;
		
	Out.Pos = mul (P , matVP );
	
	// texture
	// the light state Check 
	if(LightStateLookup(In.UV3))
	{
		Out.UV = half4(In.UV2.xy,0.0f,0.0f);
	}
	else
	{
		Out.UV = half4(In.UV.xy,0.0f,0.0f);
	}
		


	Out.Fog      = ComputeFogFactor(P, mul(P,matV));

	return Out;
}
