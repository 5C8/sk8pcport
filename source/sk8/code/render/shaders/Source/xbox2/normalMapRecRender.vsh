#include "environment_defines.h"

float4x4	matShadowVP			: VIEWPROJECTION;
float4		ConstantColour,
			ConstantLightPos,
			g_vConst;


#include "demo_shadow.hlsl"

VS_OUT_COLOR_N_LIGHT_UV_SHADOW main( VS_IN_TBN_UV_BONE In )
{
	VS_OUT_COLOR_N_LIGHT_UV_SHADOW Out;	

	half4 vPosW = mul ( half4( In.Pos, 1.0f ), matWorld );
	
	Out.Pos = mul( vPosW, matVP );

	// offset z (if non-zero) to prevent z fighting
	Out.Pos.z -= g_vConst.z;
	
	//flat shading...
	half3 vNormal = GetNormal(/*In.vNormal, */In.vTangent, In.vBinormal);
	Out.vNormal = vNormal;		

	Out.UV   = In.UV;
	Out.Color = ConstantColour;

	Out.vTexShadow = mul( vPosW, matShadowVP );
	
	// compute transform matrix to transform from world to tangent space
	half3x3	matTBN = GetTangentSpaceMatrix( In.vTangent, In.vBinormal, vNormal);

	// get world direction light
	half3		vLightP	= normalize( ConstantLightPos.xyz - vPosW );

	// transform world direction light into tangent space
	Out.vLight.xyz	= normalize( GetTangentSpaceValue( matTBN, vLightP ) );
	Out.Fog = half2(0,0);//  = mul (vPosW , matV );;
	return Out;
}
