float4x4	matVP				: VIEWPROJECTION;
float4x4	matWorld			: TRANSFORM;
float4x4	matShadowVP			: VIEWPROJECTION;

float4		ConstantColour,
			ConstantLightPos,
			g_vConst;
struct VS_IN
{
	float3	Pos				: POSITION;
	float3  vNormal         : NORMAL;
	float2	UV				: TEXCOORD0;
};

struct VS_OUT
{
	float4 Pos			:	POSITION;
	float4 Color		:	COLOR;
	float3 vNormal		:	TEXCOORD0;
	float3 vLight		:	TEXCOORD1;
	float2 UV			:	TEXCOORD2;
	float4 vTexShadow	:	TEXCOORD3;
};

#include "demo_shadow.hlsl"
VS_OUT main( VS_IN In )
{
	VS_OUT Out;	

	half4 vPosW = mul ( half4( In.Pos, 1.0f ), matWorld );
	
	Out.Pos = mul( vPosW, matVP );

	// offset z (if non-zero) to prevent z fighting
	Out.Pos.z -= g_vConst.z;
	
	//flat shading...
	Out.vNormal = normalize ( In.vNormal );		
	Out.vLight  = normalize( ConstantLightPos.xyz - vPosW );

	Out.UV   = In.UV;
	Out.Color = ConstantColour;

	Out.vTexShadow = mul( vPosW, matShadowVP );
	
	return Out;
}
