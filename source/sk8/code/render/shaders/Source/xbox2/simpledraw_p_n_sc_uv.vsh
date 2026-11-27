float4x4	matVP				: register(c0);
float4x4	matWorld			: register(c4);
float4		ConstantColour		: register(c8);
float4		ConstantLightPos	: register(c12);

struct VS_IN
{
	float4 Pos		: POSITION;
	float4 Norm		: NORMAL;
	float2 UV		: TEXCOORD0;
};

struct VS_OUT
{
	float4 Pos		: POSITION;
	float4 Colour	: COLOR;
	float2 UV		: TEXCOORD0;
};

VS_OUT main( VS_IN In )
{
	VS_OUT Out;		

	float4 P = mul ( In.Pos, matWorld);	
	Out.Pos = mul ( P, matVP );

	//flat shading...
	float4 N = mul( In.Norm, matWorld );
	N = normalize( N );

	float3 LightDirection = normalize( ConstantLightPos.xyz - P.xyz );		
	float DiffuseLight = saturate( dot( N.xyz, normalize ( ConstantLightPos.xyz ) ) );     
	    
	float3 Ambient = float3( 0.2f, 0.2f, 0.2f );
	
	Out.Colour = float4( saturate( ( ConstantColour.rgb * DiffuseLight ) + ( ConstantColour.rgb * Ambient ) ), ConstantColour.a );
	
	Out.UV = In.UV;
	   	
	return Out;
}
