#include "environment_defines.h"


VS_OUT_COLOR main( VS_IN_COLOR In )
{
	VS_OUT_COLOR Out;

	half4 pos = mul ( half4( In.Pos, 1.0f ), matWorld );
	
	Out.Pos = mul ( pos, matVP  );
	
	// pull vert slightly forward to prevent z fighting
	Out.Pos.z -= 0.001f;
	
	Out.Color = In.Color;
	
	return Out;
}
