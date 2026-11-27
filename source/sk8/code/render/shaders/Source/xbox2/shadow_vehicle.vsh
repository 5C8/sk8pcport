#include "character_defines.h"
#include "skining_impl.h"

float4 main( VS_IN_TBN_UV_BONE In ) : POSITION
{
	// I would think this version wouldn't work.. the data is int, but I'm bringing it in as a half....??  Auto conversion ??? I dunt get it
	half4x3	skinMatrix = GetSkinMatrix_Single(In.BoneIndices.x);
	
	//normal
	half4 P = half4( mul ( half4( In.Pos, 1.0 ), skinMatrix ), 1.0 );
	return mul(P , matVP );
}
