#include "environment_defines.h"


float4 heightMapScale;

struct VS_OUTPUT
{
    float4 position          : POSITION;
    float4 texCoord          : TEXCOORD0;
    float3 vLightTS          : TEXCOORD1;   // light vector in tangent space, denormalized
    float3 vViewTS           : TEXCOORD2;   // view vector in tangent space, denormalized
    float2 vParallaxOffsetTS : TEXCOORD3;   // Parallax offset vector in tangent space
    float3 vNormalWS         : TEXCOORD4;   // Normal vector in world space
    float3 vViewWS           : TEXCOORD5;   // View vector in world space
    float2 Fog				 : TEXCOORD8;
}; 
VS_OUTPUT main( VS_IN_TBN_UV_LM In )
{
	VS_OUTPUT Out;
       
    // Propagate texture coordinate through:
    Out.texCoord.xy = In.UV;
    Out.texCoord.zw = In.LM;

    // Transform the normal, tangent and binormal vectors from object space to homogeneous projection space:
   	//binormal
   	half3 vBinormalWS = mul( half4(In.vBinormal, 0), matWorld );	
	//tangent
	half3 vTangentWS = mul( half4(In.vTangent, 0), matWorld );	
	//normal
	half3 vNormalWS = GetNormal(vTangentWS, vBinormalWS);	

   // Propagate the world space vertex normal through:   
    Out.vNormalWS = vNormalWS;
    // Compute position in world space:
	half4 vPositionWS = mul (half4(In.Pos, 1.0), matWorld );
	// Transform and output input position 
	Out.position = mul (vPositionWS , matVP );
	// offset decal
	//Out.position.z -= 0.0001*Out.position.z;
	Out.Fog      = ComputeFogFactor(vPositionWS, mul(vPositionWS,matV));
                 
    // Compute and output the world view vector (unnormalized):
    half3 vViewWS = vViewPos - vPositionWS;
    Out.vViewWS = vViewWS;

    // Normalize the light and view vectors and transform it to the tangent space:
    half3x3 mWorldToTangent = transpose(half3x3( vTangentWS, vBinormalWS, vNormalWS ));
       
    // Propagate the view and the light vectors (in tangent space):
    Out.vLightTS = mul(vLightDir, mWorldToTangent);
    Out.vViewTS  = mul(vViewWS, mWorldToTangent );
       
    // Compute the ray direction for intersecting the height field profile with current view ray.
         
    // Compute initial parallax displacement direction:
    half2 vParallaxDirection = normalize(  Out.vViewTS.xy );
       
    // The length of this vector determines the furthest amount of displacement:
    half fLength         = length( Out.vViewTS );
    half fParallaxLength = sqrt( fLength * fLength - Out.vViewTS.z * Out.vViewTS.z ) / Out.vViewTS.z; 
//    half fParallaxLength = sqrt( 1 - Out.vViewTS.z * Out.vViewTS.z ) / Out.vViewTS.z; 
       
    // Compute the actual reverse parallax displacement vector:
    Out.vParallaxOffsetTS = vParallaxDirection * fParallaxLength;
       
    // Need to scale the amount of displacement to account for different height ranges
    // in height maps. This is controlled by an artist-editable parameter:
    Out.vParallaxOffsetTS *= heightMapScale.x;

	return Out;
}
