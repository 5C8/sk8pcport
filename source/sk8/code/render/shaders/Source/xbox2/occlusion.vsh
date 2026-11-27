#include "environment_defines.h"


struct VS_IN0
{
	float3 Pos				: POSITION;
};

float4 main( VS_IN0 In ) : POSITION
{
	float4 P = mul(float4(In.Pos, 1.0), matWorld);
	P = mul (P , matVP );
	return P;
}

