#include "common_defines.h"
////////////////////////////////////////////////////
float4		fDoGPUSkin;
/////////////////////////////////////////////////////////////////

float4	sunmatx;
float4	sunmatz;

float4 ghostfactor;

float4	key_light_sun_color;
float4	key_light_shadow_color;
float4	key_light_color;
float4	key_light_direction;
float4	key_light_sun_spec_color;
float4	key_light_shadow_spec_color;
float4	key_light_spec_color;
//float4	key_light_spread;

float4	sec_light_sun_color;
float4	sec_light_shadow_color;
float4	sec_light_color;
float4	sec_light_direction;
float4	sec_light_sun_spec_color;
float4	sec_light_shadow_spec_color;
float4	sec_light_spec_color;
//float4	sec_light_spread;

float4	rim_light_sun_color;
float4	rim_light_shadow_color;
float4	rim_light_color;
float4	rim_light_direction;
float4	rim_light_spread;


float4	fill_light_sun_color;
float4	fill_light_shadow_color;
float4	fill_light_color;
float4	fill_light_direction;
float4	fill_light_spread;

float4	light_sun_intensities;
float4	light_sun_spec_intensities;
float4	light_shadow_intensities;
float4	light_shadow_spec_intensities;
float4	light_intensities;
float4	light_spec_intensities;
float4	light_spec_powers;

float4 light_channels;
float4 diffuse_tint;
float4 spec_spread;
float4 spec_tint2;
float4 brightness_modulator;
// x ->diffuse y -> spec1 z -> spec2 w -> reflectivity
 
float4 zbias;

sampler eccentric;

half GetEccentricityMap(float2 uv)
{
	return  clamp(tex2D(eccentric, uv.xy).x, 0.01, 1);
}

void GetLightConstants(half inSun)
{
	light_intensities = lerp(light_shadow_intensities, light_sun_intensities, inSun);
	light_spec_intensities = lerp(light_shadow_spec_intensities, light_sun_spec_intensities, inSun);
	fill_light_color = lerp(fill_light_shadow_color, fill_light_sun_color, inSun);
	rim_light_color = lerp(rim_light_shadow_color, rim_light_sun_color, inSun);
	sec_light_color = lerp(sec_light_shadow_color, sec_light_sun_color, inSun);
	sec_light_spec_color = lerp(sec_light_shadow_spec_color, sec_light_sun_spec_color, inSun);
	key_light_color = lerp(key_light_shadow_color, key_light_sun_color, inSun);
	key_light_spec_color = lerp(key_light_shadow_spec_color, key_light_sun_spec_color, inSun);
}
float4 mipmap_control;

half4 GetKeySpec1Mask(half cSpecMask)
{
	half spec1min = spec_spread.x/255.0;
	half spec1d = 255.0/(spec_spread.y - spec_spread.x);
	return clamp((cSpecMask - spec1min)*spec1d, 0, 1) * spec_tint * spec_tint.w * brightness_modulator.y;
}

half4 GetKeySpec2Mask(half cSpecMask)
{
	half spec2min = spec_spread.z/255.0;
	half spec2d = 255.0/(spec_spread.w - spec_spread.z);
	return clamp((cSpecMask - spec2min)*spec2d, 0, 1) * spec_tint2 * spec_tint2.w * brightness_modulator.z;
}
half4 GetSpec1Mask(half cSpecMask)
{
	return GetKeySpec1Mask(cSpecMask);
}

half4 GetSpec2Mask(half cSpecMask)
{
	return GetKeySpec2Mask(cSpecMask);
}
float4 spec_spread_sec;
half4 GetSecSpec1Mask(half cSpecMask)
{
	half spec1min = spec_spread_sec.x/255.0;
	half spec1d = 255.0/(spec_spread_sec.y - spec_spread_sec.x);
	return clamp((cSpecMask - spec1min)*spec1d, 0, 1) * spec_tint * spec_tint.w * brightness_modulator.y;
}

half4 GetSecSpec2Mask(half cSpecMask)
{
	half spec2min = spec_spread_sec.z/255.0;
	half spec2d = 255.0/(spec_spread_sec.w - spec_spread_sec.z);
	return clamp((cSpecMask - spec2min)*spec2d, 0, 1) * spec_tint2 * spec_tint2.w * brightness_modulator.z;
}
float4 rimLightSpread;
float4 rimLightTint;
half4 light_anisotropicCalc(half3 normal, half3 lightDir, half3 eyeDir, half2 spread, half dtw, half fr_exp)
{ 	
	half3 B	= normalize(cross(half3(0, 1, 0), normal));
	half3 N	= normalize(normal) * spread.x;
	half3 T = cross(N, B) / spread.y;

	half3 halfVec = normalize(lightDir + eyeDir * dtw);

	half dotTH = dot(T, halfVec);
	half dotBH = dot(B, halfVec);
	half dotNH = max(0, dot(N, halfVec));
	
	half dotNL = dot(normal, lightDir);

	half outcol = clamp(dotNL * dotNH * dotNH /(dotTH * dotTH + dotBH * dotBH), 0, light_intensities.w);
	return half4(rimLightTint.xyz, 1.0f) * outcol * fresnelCalc(normal, eyeDir, fr_exp) * rimLightTint.w;
}
float4 rimLightSunCrank;
half4 GetRimLight(half3 normal, half3 eyedir, half3 sundir)
{
	half4 light = light_anisotropicCalc(normal, rim_light_direction, eyedir, rim_light_spread.xy * rimLightSpread.xy, rimLightSpread.z, rimLightSpread.w) * rim_light_color * light_intensities.w;
		
	return light * (1 + max(0, -dot(sundir, eyedir) * half4(rimLightSunCrank.xyz, 1.0) * rimLightSunCrank.w));
}
half4 GetFillLight(half3 normal)
{
	return max(0, dot(normal, fill_light_direction))*fill_light_color * light_intensities.z;
}
half4 GetKeyLightSpec()
{
	return half4(0, 0, 0, 0);
}
half4 GetKeyLightDiffuse()
{
	return half4(0, 0, 0, 0);
}
half4 GetSecLightSpec()
{
	return half4(0, 0, 0, 0);
}
half4 GetSecLightDiffuse()
{
	return half4(0, 0, 0, 0);
}

float4		fresnel_exponent;
samplerCUBE environment;
half4 GetReflection(half3 N, half3 E, half4 mask)
{
	half4 cEnvironment  = texCUBE(environment, -reflect(E, N).xyz);
	half fresnel = fresnelCalc(N, E, fresnel_exponent.x);
	return fresnel*cEnvironment*mask;
}

// Use this to sample the dynamic sunlight texture
sampler lightingTexture;

half  DoSunLighting(half4 WorldPos)
{
	// Given world position map into light space.
	half2 UV;
	UV.x = dot(sunmatx, WorldPos);
	UV.y = dot(sunmatz, WorldPos);

	// Sample the texture from this UV coord
	//return tex2D(lightingTexture , UV.xy).x;
	float4 lighttex;
	asm
	{
		tfetch2D lighttex, UV.xy, lightingTexture, FetchValidOnly = true
	};
	return lighttex.x;
}

half4  DoSunLighting4(half4 WorldPos)
{
	// Given world position map into light space.
	half2 UV;
	UV.x = dot(sunmatx, WorldPos);
	UV.y = dot(sunmatz, WorldPos);

	// Sample the texture from this UV coord
	//return tex2D(lightingTexture , UV.xy).x;
	float4 lighttex;
	asm
	{
		tfetch2D lighttex, UV.xy, lightingTexture, FetchValidOnly = true
	};
	return lighttex;
}

half GetZBias( half fScreenPosZ )
{
	half	fZ;

	fZ = zbias.z / fScreenPosZ;

	return fZ;
}
