///////////////////////////////////////////////////////////////////////////////////////////////////

#define SHADOWMAP
#define SHADOWMAPNEW
 

///////////////////////////////////////////////////////////////////////////////////////////////////
float4x4	matVP				: register(c0);
float4x4    matV				: register(c4);
float4x4	matP				: register(c8);
float4x4	lightVP				: register(c12);
float4		vViewPos			: register(c16);
float4		proxyClipXZ			: register(c17);
#ifdef SHADERDEBUG
float4		shader_debug0		: register(c19);
#endif
float4		shadow_bias			: register(c20);
float4		vLightDir;
float4		irradiance[9];
 


///////////////////////////////////////////////////////////////////////////////////////////////////
float4 spec_tint;
float4 spec_power;
float4 ambient_color;
float4 do_irradiance;
 

#include "in_out_descriptors.h"
#include "common_lighting.h"
half4 GetDiffuseTexture(sampler tex, half2 uv)
{
	half4 cDiffuse = tex2D(tex, uv);
#ifdef SHADERDEBUG
	if (shader_debug0.x != 0) cDiffuse = half4(1, 1, 1, cDiffuse.w);
#endif
	return cDiffuse;
}
half3 GetNormal(/*float3 InNormal, */float3 InTangent, float3 InBinormal)
{
	return cross(InTangent, InBinormal);
//	half3 normal = InNormal;
//#ifdef SHADERDEBUG
//	if (shader_debug0.w == 1) normal = cross(InTangent, InBinormal);
//#endif
//	return normal;
}





#ifdef SHADERDEBUG
half4 GetLightingValue(half4 diffuse, half4 specular, half4 cLightMap, half4 total)
{
	half4 rvalue = total;
	if (shader_debug0.x == 1) rvalue = cLightMap;
	else if (shader_debug0.x == 2) rvalue = specular;
	else if (shader_debug0.x == 3) rvalue = diffuse;
	return rvalue;
}
half4 GetDebugTexture(half4 cDetail,  half4 cDiffuse, half4 cEccentricity, half4 cEnvironment, half4 cNormal, half4 cSpecularMask, half4 cTotal)
{
	half4 rvalue = cTotal;
	if (shader_debug0.y == 1) rvalue = cDetail; //detail
	else if (shader_debug0.y == 2) rvalue = cDiffuse; //diffuse
	else if (shader_debug0.y == 3) rvalue = cEccentricity; //eccentricity
	else if (shader_debug0.y == 4) rvalue = cEnvironment; //environment
	else if (shader_debug0.y == 5) rvalue = cNormal; //normal
	else if (shader_debug0.y == 6) rvalue = cSpecularMask; //specularMask
	return rvalue;
}
half4 CheckAndReturnComponents(half4 outcol, half3 vN, half3 vT, half3 vB) 
{
	half4 rvalue = outcol;
	if (shader_debug0.z == 1) rvalue = half4((vN+1)/2, 1.0); 
	if (shader_debug0.z == 2) rvalue = half4((vT+1)/2, 1.0); 
	if (shader_debug0.z == 3) rvalue = half4((vB+1)/2, 1.0);
	if (shader_debug0.z == 4)
	{
		half3	vNCross = cross( vB.xzy, vT.xzy );
		rvalue = half4((vNCross+1)/2, 1.0);
	}	
    return rvalue;
} 


half4 GetShadowValue(float lightDepth, float shadowmapDepth, half4 base)
{
	half4 rvalue = base;
	if (shader_debug0.w == 1) rvalue = half4(1, 1, 1, 0) * lightDepth;
	else if (shader_debug0.w == 2) rvalue = half4(1, 1, 1, 0) * shadowmapDepth;
	else if (shader_debug0.w == 3) rvalue = half4(1, 1, 1, 0) * (((lightDepth - shadow_bias.x) <= shadowmapDepth) ? 1 : 0);
	else if (shader_debug0.w == 4)
    {
        rvalue.x = ((lightDepth - shadow_bias.x) <= shadowmapDepth) ? 1 : 0;
        rvalue.y = (lightDepth - shadow_bias.x);
        rvalue.z = shadowmapDepth;
        rvalue.w = 0;
    }
	return rvalue;
}
#endif

half3x3 GetTangentSpaceMatrix(half3 vT, half3 vB, half3 vN)
{
	return transpose(half3x3(normalize(vT), normalize(vB), normalize(vN)));
}

half3 GetTangentSpaceValue(half3x3 matTBN, half3 vIn)
{
	return mul(matTBN, vIn);
}

float4 fog_near_taper_max;
float4 fog_colour;
float4 exposure;

half2 ComputeFogFactor(half4 worldPos, half4 viewPos)
{
	return half2(worldPos.y, length(viewPos.xz));
}



/*
half4 Fog(in half height, in half depth, in half4 inColor)
{
	// Do the height fog
	const half uHeight = smoothstep(kFogHeightConfig.x, kFogHeightConfig.y, height) * kFogHeightConfig.z;
	half3 foggedColor = lerp(inColor.rgb, kFogHeightColour.rgb, uHeight);

	// Do the depth fog
	const half uDepth = smoothstep(kFogDepthConfig.x, kFogDepthConfig.y, depth) * kFogDepthConfig.z;
	foggedColor = lerp(foggedColor, kFogDepthColour.rgb, uDepth);

	// Return the color
	return(half4(foggedColor.rgb, inColor.a));
}
*/
half Fog(half fogfactor)
{
	float fog = saturate((fogfactor - fog_near_taper_max.x) * fog_near_taper_max.y);
	fog = saturate(pow(fog, fog_near_taper_max.w));

	return min(fog, fog_near_taper_max.z);
}

half4 PS_Fog_Bloom_Tone_SpecBias(half4 FinalCol, half2 FogFactor, half spec_bias)
{
	// FOGGING
	half fog = Fog(FogFactor.y);

	// Exposure
	half4 tonecol = lerp(FinalCol, fog_colour, fog)*exposure.x;

	// Brightness
	tonecol.a = saturate(dot(tonecol.rgb, half3(0.3,0.6,0.1))/8.0f) + spec_bias;
	return tonecol;
}

half4 PS_Fog_Bloom_Tone(half4 FinalCol, half2 FogFactor)
{
	// FOGGING
	half fog = Fog(FogFactor.y);

	// Exposure
	half4 tonecol = lerp(FinalCol, fog_colour, fog)*exposure.x;

	// Brightness
	tonecol.a = saturate(dot(tonecol.rgb, half3(0.3,0.6,0.1))/8.0f);


	// CSM TESTS

	return tonecol;
}

half4 PS_Fog_Tone(half4 FinalCol, half2 FogFactor)
{
	// FOGGING
	half	finalAlpha = FinalCol.a;
	half fog = Fog(FogFactor.y);
	//return half4(saturate(abs(ViewPos.z)),saturate(abs(ViewPos.z)/100.0f),saturate(abs(ViewPos.z)/10000.0f),1.0f);//lerp(FinalCol, fogColour, fog);

	// Exposure
	half4 tonecol = lerp(FinalCol, fog_colour, fog)*exposure.x;
	tonecol.a = finalAlpha;
	return tonecol;
}

/* 
sampler lightmap;
float4 LM_Hi_Col;
float4 LM_Lo_Col;

float4 LM_Mult;
float4 LM_Pow;

half4 GetLightMap(half2 uv)
{
//	return tex2D( lightmap, uv);
	half4 lm_val1, lm_val2, lm_val3, lm_val4;
	asm
	{
		tfetch2D lm_val1, uv.xy, lightmap , OffsetX = -0.5f, OffsetY = -0.5f
		tfetch2D lm_val2, uv.xy, lightmap , OffsetX =  0.5f, OffsetY = -0.5f
		tfetch2D lm_val3, uv.xy, lightmap , OffsetX = -0.5f, OffsetY =  0.5f
		tfetch2D lm_val4, uv.xy, lightmap , OffsetX =  0.5f, OffsetY =  0.5f
	};

	half4 lm_val1234  = (lm_val1 + lm_val2 + lm_val3 + lm_val4) *0.25f;
	return lm_val1234;

	//half4 lm_val1234;
	//lm_val1234.x = tex2D( lightmap, uv + half2(-0.5f/1024.0f, -0.5f/1024.0f)).g;
	//lm_val1234.y = tex2D( lightmap, uv + half2(0.5f/1024.0f, -0.5f/1024.0f)).g;
	//lm_val1234.z = tex2D( lightmap, uv + half2(-0.5f/1024.0f, 0.5f/1024.0f)).g;
	//lm_val1234.w = tex2D( lightmap, uv + half2(0.5f/1024.0f, 0.5f/1024.0f)).g;

	//half lm_val = dot(lm_val1234, half4(0.25,0.25,0.25,0.25));
	//
	//lm_val = pow((lm_val * LM_Mult), LM_Pow);
	//half4 lm_col = lerp(LM_Lo_Col, LM_Hi_Col, lm_val);
	//lm_col.a = 1.0f;
	//return lm_col;

} 
*/
