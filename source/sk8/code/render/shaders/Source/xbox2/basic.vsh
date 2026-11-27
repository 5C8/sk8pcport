#include "environment_defines.h"

float4		objColor			: OBJCOLOR;

VS_OUT_COLOR main(VS_IN In )
{
	VS_OUT_COLOR Out;

	half4 pos = mul ( half4( In.Pos, 1.0f ), matWorld );
	
	Out.Pos = mul ( pos, matVP  );
	
	Out.Color = objColor;
	
	return Out;
}
