#include "common_defines.h"

float4x4	matWorld;

float4 second_spec;
float4 spec_tint2;
float4 spec_multiplier;
float4 spec_tint_sheen;
float4 spec_shadow_mintapermax;


half4 GetSheenSpecularLighting(half3 N, half3 E, half mask)
{
	half3  H = normalize(N + E);
	half ks = pow(1-clamp(dot(N, E), 0, 1),spec_power.z);
	half4 rvalue = ks*spec_tint_sheen*spec_multiplier.z*mask;
	rvalue.a *= spec_multiplier.w;
	return rvalue;
}
half4 GetSecondSpecularLighting(half3 N, half3 E, half mask, half4 shadow)
{
	half3 lightdir = half3(-vLightDir.x, vLightDir.y, -vLightDir.z);

	half ks = blinn_specular(N, E, lightdir, spec_power.y);
	half4 scale = saturate( (shadow - spec_shadow_mintapermax.x) * spec_shadow_mintapermax.y) * spec_shadow_mintapermax.z;
	half4 rvalue = (ks*spec_tint2*second_spec.x*spec_multiplier.y)*scale*mask;
	rvalue.a *= spec_multiplier.w;
	return rvalue;
}
half4 GetSpecularLighting(half3 N, half3 E, half mask, half4 shadow, half3 faceN)
{ 
	half ks = blinn_specular(N, E, vLightDir.xyz, spec_power.x);
	half4 scale = saturate( (shadow - spec_shadow_mintapermax.x) * spec_shadow_mintapermax.y) * spec_shadow_mintapermax.z;
	half4 rvalue = ks*spec_tint*spec_multiplier.x*scale*mask;
	rvalue.a *= spec_multiplier.w;
	return  rvalue + GetSheenSpecularLighting(lerp(N, faceN, spec_shadow_mintapermax.w), E, mask);
}

half4 GetSpecularLighting_TangentSpace(half3 N, half3 E, half3 L, half mask, half4 shadow)
{
	half ks = blinn_specular(N, E, L, spec_power.x);
	half4 scale = saturate( (shadow - spec_shadow_mintapermax.x) * spec_shadow_mintapermax.y) * spec_shadow_mintapermax.z;
	half4 rvalue = ks*spec_tint*spec_multiplier.x*mask;
	rvalue.a *= spec_multiplier.w;
	return rvalue + GetSheenSpecularLighting(lerp(N,half3(0, 1, 0), spec_shadow_mintapermax.w), E, mask);
}
half4 GetDoubleSpecularLighting(half3 N, half3 E, half mask, half4 shadow, half3 faceN)
{
	half4 rvalue = GetSpecularLighting(N, E, mask, shadow, faceN);
//	rvalue += GetSecondSpecularLighting(N, E, mask, shadow);
	return rvalue;
}
half4 GetAnisotropicSpecularLighting(half3 N, half3 E, half3 T, half3 B, half mask, half4 shadow)
{
	half ks = ward_anisotropic(N, E, vLightDir, T, B, spec_power.x, spec_power.y);
	half scale = saturate( (shadow - spec_shadow_mintapermax.x) * spec_shadow_mintapermax.y) * spec_shadow_mintapermax.z;
	half4 rvalue = ks*spec_tint*spec_power.z*mask;
	rvalue.a *= spec_multiplier.w;
	return rvalue;
}

//Soner: I had to do this, since we have problems with uploading array variables to PS3 pixelshaders.
float4 palette;

static const half4 mypalette[2] = 
{
	half4(1, 1, 1, 1),
	half4(palette.r, palette.g, palette.b, 1),
};
half4 GetPalette_Mask(half on)
{
	half4 rvalue = half4(1, 1, 1, 1);
	if (on == 0.0) rvalue = palette;
	return rvalue;
}
half4 GetPalette_NoMask()
{
	return palette;
}

float4		fresnel_exponent;
//x -> is the fresnel exponent
//w -> is the lowest value that the reflection is available
samplerCUBE environment;
half4 GetReflection(half3 N, half3 E, half mask)
{
	half4 cEnvironment  = texCUBE(environment, -reflect(E, N).xyz);
	half fresnel = fresnelCalc(N, E, fresnel_exponent.x);
	return fresnel*cEnvironment*step(fresnel_exponent.w, mask)*mask;
}