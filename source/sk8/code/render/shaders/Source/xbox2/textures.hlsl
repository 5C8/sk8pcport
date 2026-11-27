texture diffuseMap	: diffuseMap
<
	string TextureType = "2D";
>;
sampler diffuseTexture : register(s4) = sampler_state
{
	Texture 	= <diffuseMap>;
	MinFilter   = Linear;
	MagFilter   = Linear;
	MipFilter   = Linear;
};

texture normalMap	: normalMap
<
	string TextureType = "2D";
>;
sampler normalTexture : register(s5) = sampler_state
{
	Texture 	= <normalMap>;
	MinFilter   = Point;
	MagFilter   = Point;
	MipFilter   = Point;
};

texture specularMap	: specularMap
<
	string TextureType = "2D";
>;
sampler specularTexture : register(s6) = sampler_state
{
	Texture 	= <specularMap>;
	MinFilter   = Linear;
	MagFilter   = Linear;
	MipFilter   = Linear;
};

texture environmentMap	: environmentMap
<
	string TextureType = "2D";
>;
sampler reflectedTexture : register(s7) = sampler_state
{
	Texture 	= <environmentMap>;
	MinFilter   = Linear;
	MagFilter   = Linear;
	MipFilter   = Linear;
};

texture lightMap	: lightMap
<
	string TextureType = "2D";
>;
sampler lightMapTexture : register(s8) = sampler_state
{
	Texture 	= <lightMap>;
	MinFilter   = Linear;
	MagFilter   = Linear;
	MipFilter   = Linear;
};
