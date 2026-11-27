#include "environment_defines.h"

float4		objColor			: OBJCOLOR;

struct VS_IN0
{
	float4 Pos		: POSITION;
	float2 UV		: TEXCOORD0;
};
   
VS_OUT_UV_NOPOS main(VS_IN0 In )
{
	VS_OUT_UV_NOPOS Out;

	half4 pos = mul (  In.Pos , matWorld );
	
	Out.Pos = mul ( pos, matVP  );
	Out.UV = In.UV;
	
	return Out;
}
