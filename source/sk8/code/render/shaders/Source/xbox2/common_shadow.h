//-----------------------------------------------------------------------------
// Function: ShadowTest
//-----------------------------------------------------------------------------
float4 shadow_color;
float4 bias;

sampler shadowTexture;

float4	CSM_0_Mat_Row0;
float4	CSM_0_Mat_Row1;
float4	CSM_0_Mat_Row2;

float4	CSM_1_Mat_Row0;
float4	CSM_1_Mat_Row1;
float4	CSM_1_Mat_Row2;

float4	CSM_2_Mat_Row0;
float4	CSM_2_Mat_Row1;
float4	CSM_2_Mat_Row2;

sampler shadowTexture_CSM0;

float4 MakeShadowColor(float shadow_intensity)
{
	return max(float4(shadow_intensity,shadow_intensity,shadow_intensity,1.0), shadow_color);
}

float4 CSM_Shadow(in float4 worldPos, out float lightZ)
{
	float4 lightSpace;
	float4 col =  float4(1,1,1,1);

	float half_texel = 0.0f;//-0.0009765625;
	float2 UV= float2(-1,-1);

// MAP 2
	lightSpace.x = dot(CSM_2_Mat_Row0, worldPos);
	lightSpace.y = dot(CSM_2_Mat_Row1, worldPos);
	lightSpace.z = dot(CSM_2_Mat_Row2, worldPos);

	float EDGE = 0.99f;

	if(  (lightSpace.x>=-EDGE) && (lightSpace.x<=EDGE) && (lightSpace.y>=-EDGE) && (lightSpace.y<=EDGE))
	{
		UV =  (lightSpace.xy*float2(0.125f,-0.5f)) +float2(0.625f+half_texel,0.5f+half_texel) ;
	}

	//MAP 1
	lightSpace.x = dot(CSM_1_Mat_Row0, worldPos);
	lightSpace.y = dot(CSM_1_Mat_Row1, worldPos);
//	lightSpace.z = dot(CSM_1_Mat_Row2, worldPos);

	if(  (lightSpace.x>=-EDGE) && (lightSpace.x<=EDGE) && (lightSpace.y>=-EDGE) && (lightSpace.y<=EDGE))
	{
		UV =  (lightSpace.xy*float2(0.125f,-0.5f)) +float2(0.375f+half_texel,0.5f+half_texel) ;
	}

	//MAP 0
	lightSpace.x = dot(CSM_0_Mat_Row0, worldPos);
	lightSpace.y = dot(CSM_0_Mat_Row1, worldPos);
//	lightSpace.z = dot(CSM_0_Mat_Row2, worldPos);

	if(  (lightSpace.x>=-EDGE) && (lightSpace.x<=EDGE) && (lightSpace.y>=-EDGE) && (lightSpace.y<=EDGE))
	{
		UV =   (lightSpace.xy*float2(0.125f,-0.5f)) + float2(0.125f+half_texel,0.5f+half_texel) ;

	}
	col = tex2D( shadowTexture_CSM0, UV.xy );

	lightZ = lightSpace.z;

	return col;
}


half CSM_ShadowMap_PS(float4 worldPos,	float nDotL)
{
	float lightZ = 0;
	// CSM Method
	float4 moments = CSM_Shadow(worldPos, lightZ);

	float lightFragDepth = dot(CSM_0_Mat_Row2, worldPos);

	if(moments.y == 0.0f)	
		return 1.0f;			// Empty Space

	if( lightFragDepth  - shadow_bias.x  < moments.x )
		return 1.0f;			// Not in shadow
	else
	{
		float fDist = length(vViewPos - worldPos);

		// start fading after the pixel is at least shadow_bias.z distance from the camera and fade it out completely in shadow_bias.z steps
		return ( 1 - (moments.y * (1.0 - (saturate(( (fDist - shadow_bias.z) / shadow_bias.y))))));
	}
}

void ShadowJitter4_PS(in float4 worldPos,	in float nDotL, out half shadow)
{
	// CSM Method
	shadow = max(0,nDotL) * CSM_ShadowMap_PS(worldPos,1);
}

