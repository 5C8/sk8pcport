#include "character_defines.h"
#include "skining_impl.h"

float4 main( VS_IN_N_UV_BONE In ) : POSITION
{
	// I would think this version wouldn't work.. the data is int, but I'm bringing it in as a half....??  Auto conversion ??? I dunt get it
	float4 row0, row1, row2;
	GetSkinMatrix_4(In.BoneWeights, In.BoneIndices , row0, row1, row2);

	float4 P;
	float4 INP1 = float4( In.Pos, 1.0 );
	P.x = dot(INP1, row0);
	P.y = dot(INP1, row1);
	P.z = dot(INP1, row2);
	P.w = 1.0f;
	return mul(P , matVP );

}
