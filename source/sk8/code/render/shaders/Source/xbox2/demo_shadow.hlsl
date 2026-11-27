//-----------------------------------------------------------------------------
// Function: ShadowTest
//-----------------------------------------------------------------------------
#if defined(rwgDEVICE_XBOX2)
# define SMAP_SIZE 1600
#else
# define SMAP_SIZE 2048
#endif

#define JITTER_SIZE 32
#define NUM_JITTER_SAMPLES	16


// shadow-map
texture shadowMap		: ShadowMap
<
	string TextureType = "2D";
>;

sampler shadowTexture : register(s3) = sampler_state
{
	Texture 	= <shadowMap>;
	MinFilter   = Linear;
	MagFilter   = Linear;
	MipFilter   = Linear;
};

// jitter-map
texture jitterMap		: JitterTexture
<
	string TextureType = "3D";
>;

sampler3D jitterTexture : register(s4) = sampler_state
{
	Texture 	= <jitterMap>;
	MinFilter   = Nearest;
	MagFilter   = Nearest;
	MipFilter   = Nearest;
};

float ShadowTest( float2 uv, float lightDepth )
{
	return (tex2D( shadowTexture, uv).r < lightDepth ) ? 0.0f : 1.0f;
}

#define BIAS    0.005f

float ComputeLightDepth( float4 lightPos, float nDotL )
{
    //nDotL = nDotL*0.5f+0.5f;
    float depthBias = BIAS + (1.0f - nDotL)*BIAS;
    float lightDepth = (lightPos.z )/ lightPos.w - depthBias;
    return lightDepth;
}

void ShadowHard_PS(
	in float4 lightPos,				// position in light space
	in float3 normal,				// Normal (must be in the same space as the other input vectors)
	in float3 lightDir, 			// The Negated and Normalized Light Direction Vector
	out float shadow				// shadow factor
	)
{
		// offset shadow
	float lightDepth = ComputeLightDepth( lightPos, 0.0f );
    float2 shadowTexC = 0.5 * lightPos.xy / lightPos.w + float2( 0.5, 0.5 );
#if !defined(rwgDEVICE_PSGL)
    shadowTexC.y = 1.0f - shadowTexC.y;
#endif
	shadow = ShadowTest( shadowTexC, lightDepth);
}

void ShadowBlur9_PS(
	in float4 lightPos,				// position in light space
	in float3 normal,				// Normal (must be in the same space as the other input vectors)
	in float3 lightDir, 			// The Negated and Normalized Light Direction Vector
	out float shadow				// shadow factor
	)
{
	shadow = 0.0f;
    float nDotL = dot( normal, lightDir );
    float lightDepth = ComputeLightDepth( lightPos, nDotL);

    //if( nDotL > 0 )
    {
        float2 shadowTexC = 0.5 * lightPos.xy / lightPos.w + float2( 0.5, 0.5 );
#if !defined(rwgDEVICE_PSGL)
        shadowTexC.y = 1.0f - shadowTexC.y;
#endif
		for (int y=-2; y<1; y++)
			for (int x=-2; x<1; x++)
            {
				float2 coord = shadowTexC;

				coord.xy += (float2(x,y)/SMAP_SIZE);
				shadow += ShadowTest( coord, lightDepth);
			}
		shadow /= 9;
	}
}

void ShadowBlur12_PS(
	in float4 lightPos,				// position in light space
	in float3 normal,				// Normal (must be in the same space as the other input vectors)
	in float3 lightDir, 			// The Negated and Normalized Light Direction Vector
	out float shadow				// shadow factor
	)
{
	shadow = 0.0f;
    float nDotL = dot( normal, lightDir );
    float lightDepth = ComputeLightDepth( lightPos, nDotL);
    //if( nDotL > 0 )
    {
        float2 shadowTexC = 0.5 * lightPos.xy / lightPos.w + float2( 0.5, 0.5 );
#if !defined(rwgDEVICE_PSGL)
        shadowTexC.y = 1.0f - shadowTexC.y;
#endif
		for (int y=-2; y<1; y++)
			for (int x=-2; x<2; x++)
            {
				float2 coord = shadowTexC;

				coord.xy += (float2(x,y)/SMAP_SIZE);
				shadow += ShadowTest( coord, lightDepth);
			}
		shadow = smoothstep(2,12, shadow);
	}
}


   
void ShadowJitter4_PS(
	in float4 lightPos,				// position in light space
	in float2 screenPos,			// position in screen space (0..1024, 0..768)
	in float3 normal,				// Normal (must be in the same space as the other input vectors)
	in float3 lightDir, 			// The Negated and Normalized Light Direction Vector
	out float shadow				// shadow factor
	)
{
	shadow = 0.0f;
    float2 shadowTexC = 0.5 * lightPos.xy / lightPos.w + float2( 0.5, 0.5 );
    shadowTexC.y = 1.0f - shadowTexC.y;
    
    float nDotL = dot( normal, lightDir );
	//if( nDotL > 0 ) // generally slower, branching breaks 
	{
		// offset shadow
		float lightDepth = ComputeLightDepth( lightPos, nDotL );
		
		//
		float4 FilterSize = 1.0f*float4( 1.0f/SMAP_SIZE, 1.0f/SMAP_SIZE, 1.0f/SMAP_SIZE, 1.0f/SMAP_SIZE );
		float4 JitterScale = float4( 1.0f/JITTER_SIZE, 1.0f/JITTER_SIZE, 0, 0 );
		float fsize = lightPos.w * FilterSize.w;
		float4 jcoord = {screenPos.xy*JitterScale.xy, 0, 0};
		float4 jitter;
		float4 coord;
		

		// Perform 8 test samples
		jitter = (2 * tex3D(jitterTexture, jcoord) - 1.0);
		jcoord.z += 0.03125f;
		coord.xy = jitter.xy * FilterSize.xy + shadowTexC;
		shadow += ShadowTest( coord, lightDepth);
		coord.xy = jitter.xy * FilterSize.xy + shadowTexC;
		shadow += ShadowTest( coord, lightDepth);

		jitter = (2 * tex3D(jitterTexture, jcoord) - 1.0);
		jcoord.z += 0.03125f;
		coord.xy = jitter.xy * FilterSize.xy + shadowTexC;
		shadow += ShadowTest( coord, lightDepth);
		coord.xy = jitter.xy * FilterSize.xy + shadowTexC;
		shadow += ShadowTest( coord, lightDepth);
		
		shadow /= 4;
	}
}
 
void ShadowJitter16_PS(
	in float4 lightPos,				// position in light space
	in float2 screenPos,			// position in screen space (0..1024, 0..768)
	in float3 normal,				// Normal (must be in the same space as the other input vectors)
	in float3 lightDir, 			// The Negated and Normalized Light Direction Vector
	out float shadow				// shadow factor
	)
{
	shadow = 0.0f;
    float2 shadowTexC = 0.5 * lightPos.xy / lightPos.w + float2( 0.5, 0.5 );
    shadowTexC.y = 1.0f - shadowTexC.y;
    
    float nDotL = dot( normal, lightDir );
	//if( nDotL > 0 )
	{
		// offset shadow
		float lightDepth = ComputeLightDepth( lightPos, nDotL );
		
		//
		float4 FilterSize = 2.0f*float4( 1.0f/SMAP_SIZE, 1.0f/SMAP_SIZE, 1.0f/SMAP_SIZE, 1.0f/SMAP_SIZE );
		float4 JitterScale = float4( 1.0f/JITTER_SIZE, 1.0f/JITTER_SIZE, 0, 0 );
		float fsize = lightPos.w * FilterSize.w;
		float4 jcoord = {screenPos.xy*JitterScale.xy, 0, 0};
		float4 jitter;
		float4 coord;
		

		// Perform 8 test samples
		jitter = (2 * tex3D(jitterTexture, jcoord) - 1.0);
		jcoord.z += 0.03125f;
		coord.xy = jitter.xy * FilterSize.xy + shadowTexC;
		shadow += ShadowTest( coord, lightDepth);
		coord.xy = jitter.xy * FilterSize.xy + shadowTexC;
		shadow += ShadowTest( coord, lightDepth);

		jitter = (2 * tex3D(jitterTexture, jcoord) - 1.0);
		jcoord.z += 0.03125f;
		coord.xy = jitter.xy * FilterSize.xy + shadowTexC;
		shadow += ShadowTest( coord, lightDepth);
		coord.xy = jitter.xy * FilterSize.xy + shadowTexC;
		shadow += ShadowTest( coord, lightDepth);

		jitter = (2 * tex3D(jitterTexture, jcoord) - 1.0);
		jcoord.z += 0.03125f;
		coord.xy = jitter.xy * FilterSize.xy + shadowTexC;
		shadow += ShadowTest( coord, lightDepth);
		coord.xy = jitter.xy * FilterSize.xy + shadowTexC;
		shadow += ShadowTest( coord, lightDepth);

		jitter = (2 * tex3D(jitterTexture, jcoord) - 1.0);
		jcoord.z += 0.03125f;
		coord.xy = jitter.xy * FilterSize.xy + shadowTexC;
		shadow += ShadowTest( coord, lightDepth);
		coord.xy = jitter.xy * FilterSize.xy + shadowTexC;
		shadow += ShadowTest( coord, lightDepth);

		if( (shadow > 0) && (shadow < 8) ) 
		{		
			for(int i = 0; i < (NUM_JITTER_SAMPLES - 8)/2; i++) 
			{
				jitter = (2 * tex3D(jitterTexture, jcoord) - 1.0);
				jcoord.z += 0.03125f;
				coord.xy = jitter.xy * FilterSize.xy + shadowTexC;
				shadow += ShadowTest( coord, lightDepth);
				coord.xy = jitter.xy * FilterSize.xy + shadowTexC;
				shadow += ShadowTest( coord, lightDepth);
 			}
 			shadow /= NUM_JITTER_SAMPLES;
		} 
		else 
		{
			shadow /= 8;
		}	
	}
}