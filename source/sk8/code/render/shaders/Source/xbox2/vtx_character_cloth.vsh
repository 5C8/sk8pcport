#include "character_defines.h"
#include "skining_impl.h"

VS_OUT_UV_NORMAL_TANGENT_BINORMAL main( VS_IN_TBN_UV_BONE In )
{
	VS_OUT_UV_NORMAL_TANGENT_BINORMAL Out;

	float4 row0, row1, row2;
	GetSkinMatrix_4(In.BoneWeights, In.BoneIndices , row0, row1, row2);
	
	float4 P;

	if ( fDoGPUSkin.x < 1.0 )
	{	
		P				= mul( half4( OffsetPos(In.Pos), 1.0 ), matWorld );
		Out.vBinormal	= mul( In.vBinormal, (half4x3)matWorld); 
		Out.vTangent	= mul( In.vTangent, (half4x3)matWorld);
		Out.vNormal		= mul( In.vNormal, (half4x3)matWorld);
	}
	else
	{
		float4 INP1 = float4( OffsetPos(In.Pos), 1.0 );
		P.x = dot(INP1, row0);
		P.y = dot(INP1, row1);
		P.z = dot(INP1, row2);
		P.w = 1.0f;
			
		Out.vBinormal.x = dot(In.vBinormal.xyz, row0.xyz);
		Out.vBinormal.y = dot(In.vBinormal.xyz, row1.xyz);
		Out.vBinormal.z = dot(In.vBinormal.xyz, row2.xyz);
		
		Out.vTangent.x	= dot(In.vTangent.xyz, row0.xyz);
		Out.vTangent.y	= dot(In.vTangent.xyz, row1.xyz);
		Out.vTangent.z	= dot(In.vTangent.xyz, row2.xyz);

		Out.vNormal.x	= dot(In.vNormal.xyz, row0.xyz);
		Out.vNormal.y	= dot(In.vNormal.xyz, row1.xyz);
		Out.vNormal.z	= dot(In.vNormal.xyz, row2.xyz);
	}	

	//position
	Out.vPos = P.xyz;
	Out.Pos = mul (P , matVP );
	
	Out.Pos.z += GetZBias( Out.Pos.z );
	
	//texture
	Out.UV = half4(In.UV.xy,0.0f,0.0f);
	Out.Fog      = ComputeFogFactor(P, mul(P,matV));

	return Out;
}
