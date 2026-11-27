#include "character_defines.h"
#include "skining_impl.h"

struct VS_IN0
{
	float3	Pos				: POSITION;
	float3  vNormal         : NORMAL;
	float2	UV1				: TEXCOORD0;
	float2	UV2				: TEXCOORD1;
    float3  vBinormal		: BINORMAL;
    float3  vTangent		: TANGENT;
	float4	BoneIndices     : BLENDINDICES;
	float4  BoneWeights     : BLENDWEIGHT;
};

VS_OUT_UV_NORMAL_TANGENT_BINORMAL main( VS_IN0 In )
{
	VS_OUT_UV_NORMAL_TANGENT_BINORMAL Out;
	
	float4 row0, row1, row2;
	GetSkinMatrix_4(In.BoneWeights, In.BoneIndices , row0, row1, row2);
	
	float4 P;
	float4 INP1 = float4( OffsetPos(In.Pos), 1.0 );
	P.x = dot(INP1, row0);
	P.y = dot(INP1, row1);
	P.z = dot(INP1, row2);
	P.w = 1.0f;
	
	half3 vBinormal = cross(In.vNormal, half3(0, 0, 1));
	half3 vTangent = cross(In.vNormal, vBinormal);
	vBinormal = cross(vTangent, In.vNormal);
	Out.vBinormal.x = dot(vBinormal.xyz, row0.xyz);
	Out.vBinormal.y = dot(vBinormal.xyz, row1.xyz);
	Out.vBinormal.z = dot(vBinormal.xyz, row2.xyz);
	
	Out.vTangent.x = dot(vTangent.xyz, row0.xyz);
	Out.vTangent.y = dot(vTangent.xyz, row1.xyz);
	Out.vTangent.z = dot(vTangent.xyz, row2.xyz);

	Out.vNormal.x = dot(In.vNormal.xyz, row0.xyz);
	Out.vNormal.y = dot(In.vNormal.xyz, row1.xyz);
	Out.vNormal.z = dot(In.vNormal.xyz, row2.xyz);

	//position
	Out.vPos = P;
	Out.Pos = mul (P , matVP );
	Out.Pos.z += GetZBias( Out.Pos.z );
	
	//texture
	Out.UV.xy = In.UV1;
	Out.UV.zw = In.UV2;
	Out.Fog  = ComputeFogFactor(P, mul(P,matV));;

	return Out;
}
