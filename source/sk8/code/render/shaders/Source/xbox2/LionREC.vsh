#include "environment_defines.h"

struct VS_IN0 
{ 
	float3 ObjPos		: POSITION;							// Object space position 
	float4 Color		: COLOR;							// Interpolated color from
	float2 UV1			: TEXCOORD0;						// Vertex texture coordinate
	float2 UV2			: TEXCOORD1;						// Vertex texture coordinate
	float2 MiscData		: TEXCOORD2;						// Vertex texture coordinate
};

struct VS_OUT0 
{ 
	float4 ProjPos		: POSITION;							// Projected space position 
	float4 Color		: COLOR;								// Interpolated color from
	float2 UV			: TEXCOORD0;								// Vertex texture coordinate
	float2 Fog			: TEXCOORD1;								

}; 

VS_OUT0 main( VS_IN0 In ) 
{
	VS_OUT0 Out;

	Out.ProjPos = mul( half4(In.ObjPos, 1), matVP );	// Transform vertex into projected space and 
	Out.UV = In.UV1;									// Transfer texture coordinate
	Out.Color = In.Color;								// Transfer texture coordinate
	Out.Fog      = ComputeFogFactor(half4(In.ObjPos, 1.0), mul(half4(In.ObjPos, 1.0),matV));

	return Out;
}
