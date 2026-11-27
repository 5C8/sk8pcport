#include "environment_defines.h"

float4 vTrafficLightsStatus_2;

bool TrafficLightStateLookup(half2 lookUpUV)
{
	const int lookUpColorVectorIndex = floor(lookUpUV.x * 4.0f);
	
	half stateVal = vTrafficLightsStatus_2[lookUpColorVectorIndex];
	
	return (stateVal > 1.0f);
}

VS_OUT_UV_NOSHADOW main( VS_IN_UV3 In )
{
	VS_OUT_UV_NOSHADOW Out;

	//position
	half4 P = mul ( half4( In.Pos, 1.0 ), matWorld );
	Out.Pos = mul (P , matVP );	

	// texture
	// the light state Check 
	if(TrafficLightStateLookup(In.UV2))
	{
		Out.UV = half4(In.UV1.xy,0.0f,0.0f);
	}
	else
	{
		Out.UV = half4(In.UV.xy,0.0f,0.0f);
	}
	
	Out.Fog      = ComputeFogFactor(P, mul(P,matV));


	return Out;
}
