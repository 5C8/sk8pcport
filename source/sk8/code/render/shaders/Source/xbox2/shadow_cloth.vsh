#include "character_defines.h"
#include "skining_impl.h"

float4 main( VS_IN_TBN_UV_BONE In ) : POSITION
{
	float4 row0, row1, row2; 
	GetSkinMatrix_4(In.BoneWeights, In.BoneIndices , row0, row1, row2);
	
	float4 P;

	if ( fDoGPUSkin.x < 1.0 )
	{	
		P = mul( half4( OffsetPos(In.Pos), 1.0 ), matWorld );
	}
	else
	{
		float4 INP1 = float4( OffsetPos(In.Pos), 1.0 );
		P.x = dot(INP1, row0);
		P.y = dot(INP1, row1);
		P.z = dot(INP1, row2);
		P.w = 1.0f;
	}
								
	//position
	return mul(P , matVP );
}
