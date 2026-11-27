#include "environment_defines.h"


float4		ConstantColour;//	: register(c8);


struct VS_OUT
{
	float4 Pos		: POSITION;
	float2 UV		: TEXCOORD0;
	float4 Temp		: TEXCOORD1;
};

VS_OUT main( VS_IN_UV In )
{
	VS_OUT Out;	
	Out.Temp = mul ( In.Pos, matWorld)+ConstantColour;	
	Out.Pos = float4(In.Pos, 1.0);
	Out.UV = In.UV;
	return Out;
}
