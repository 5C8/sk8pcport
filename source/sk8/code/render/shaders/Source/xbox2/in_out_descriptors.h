struct VS_IN
{
	float3 Pos		: POSITION;
};


struct VS_IN_COLOR
{
	float3 Pos		: POSITION;
	float4 Color	: COLOR;
};
struct VS_IN_N
{
	float3	Pos				: POSITION;
	float3  vNormal         : NORMAL;
};
struct VS_IN_UV
{
	float3 Pos		: POSITION;
	float2 UV		: TEXCOORD0;
};
struct VS_IN_UV3
{
	float3 Pos		: POSITION;
	float2 UV		: TEXCOORD0;
	float2 UV1		: TEXCOORD1;
	float2 UV2		: TEXCOORD2;
};
struct VS_IN_N_UV
{
	float3	Pos				: POSITION;
	float3  vNormal          : NORMAL;
	float2	UV			: TEXCOORD0;
};
struct VS_IN_N_BONE
{
	float3	Pos				: POSITION;
	float3  vNormal         : NORMAL;
	float4	BoneIndices     : BLENDINDICES;
	float4  BoneWeights     : BLENDWEIGHT;
};
struct VS_IN_N_UV_BONE
{
	float3	Pos				: POSITION;
	float3  vNormal         : NORMAL;
	float2	UV				: TEXCOORD0;
	float4	BoneIndices     : BLENDINDICES;
	float4  BoneWeights     : BLENDWEIGHT;
};
struct VS_IN_TBN_UV
{
	float3	Pos				: POSITION;
//	float3  vNormal         : NORMAL;
	float2	UV				: TEXCOORD0;
	float3	vTangent		: TANGENT;
	float3	vBinormal		: BINORMAL;
};
struct VS_IN_TBN_UV_LM
{
	float3	Pos				: POSITION;
//	float3  vNormal         : NORMAL;
	float2	UV				: TEXCOORD0;
	float2	LM				: TEXCOORD1;
	float3	vTangent		: TANGENT;
	float3	vBinormal		: BINORMAL;

};
struct VS_IN_TBN_UV_LM_UV2
{
	float3	Pos				: POSITION;
//	float3  vNormal         : NORMAL;
	float2	UV0			    : TEXCOORD0;
	float2	LM				: TEXCOORD1;
	float2	UV1				: TEXCOORD2;
	float3	vTangent		: TANGENT;
	float3	vBinormal		: BINORMAL;

};
 
struct VS_IN_TBN_UV_BONE
{
	float3	Pos				: POSITION;
	float3  vNormal         : NORMAL;
	float2	UV				: TEXCOORD0;
	float3	vTangent		: TANGENT;
	float3	vBinormal		: BINORMAL;
	float4	BoneIndices     : BLENDINDICES;
	float4  BoneWeights     : BLENDWEIGHT;
};
struct VS_IN_TBN_UV2_BONE
{
	float3	Pos				: POSITION;
	float3  vNormal         : NORMAL;
	float2	UV0				: TEXCOORD0;
	float2	UV1				: TEXCOORD1;
	float3	vTangent		: TANGENT;
	float3	vBinormal		: BINORMAL;
	float4	BoneIndices     : BLENDINDICES;
	float4  BoneWeights     : BLENDWEIGHT;
};
struct VS_IN_TBN_UV3_BONE
{
	float3	Pos				: POSITION;
	float3  vNormal         : NORMAL;
	float2	UV				: TEXCOORD0;
	float2	UV2				: TEXCOORD1;
	float2	UV3				: TEXCOORD2;
	float3	vTangent		: TANGENT;
	float3	vBinormal		: BINORMAL;
	float4	BoneIndices     : BLENDINDICES;
	float4  BoneWeights     : BLENDWEIGHT;
};
struct VS_IN_N_UV_LM
{
	float3 Pos				: POSITION;
	float3 vNormal			: NORMAL;
	float2 UV				: TEXCOORD0;
	float2 LM				: TEXCOORD1;
};
struct VS_IN_UV_LM
{
	float3 Pos				: POSITION;
	float2 UV				: TEXCOORD0;
	float2 LM				: TEXCOORD1;
};
struct VS_IN_DECAL_TBN
{
	float3	Pos				: POSITION;
//	float3  vNormal         : NORMAL;
	float2	UV0				: TEXCOORD0;
	float2	LM				: TEXCOORD1;
	float2	UV1			    : TEXCOORD2;
	float3	vTangent		: TANGENT;
	float3	vBinormal		: BINORMAL;
};

struct VS_IN_DECAL2_TBN
{
	float3	Pos				: POSITION;
//	float3  vNormal         : NORMAL;
	float2	UV0				: TEXCOORD0;
	float2	LM				: TEXCOORD1;
	float2	UV1			    : TEXCOORD2;
	float2	UV2			    : TEXCOORD3;
	float3	vTangent		: TANGENT;
	float3	vBinormal		: BINORMAL;
};
struct VS_IN_DECAL2
{
	float3	Pos				: POSITION;
	float3  vNormal         : NORMAL;
	float2	UV0			    : TEXCOORD0;
	float2	LM				: TEXCOORD1;
	float2	UV1				: TEXCOORD2;
	float2	UV2			    : TEXCOORD3;
};

struct VS_IN_DECAL
{
	float3	Pos				: POSITION;
	float3  vNormal         : NORMAL;
	float2	UV0			    : TEXCOORD0;
	float2	LM				: TEXCOORD1;
	float2	UV1				: TEXCOORD2;
	float2	UV2			    : TEXCOORD3;
};
//////////////////////////////////////////////////////////////////////////

struct VS_OUT_COLOR_N_LIGHT_UV_SHADOW
{
	float4	Pos			:	POSITION;
	float4	Color		:	COLOR;
	float3	vNormal		:	TEXCOORD0;
	float3	vLight		:	TEXCOORD1;
	float2	UV			:	TEXCOORD2;
	float4	vTexShadow	:	TEXCOORD3;
	float2  Fog		:   TEXCOORD4;
};

struct VS_OUT_COLOR
{
	float4 Pos		: POSITION;
	float4 Color	: COLOR;
};
struct VS_OUT_COLOR_UV
{
	float4 Pos		: POSITION;
	float4 Color	: COLOR;
	float2 UV		: TEXCOORD0;
};

struct VS_OUT_SIMPLE
{
	float4 Pos				: POSITION;
	float4 Color			: COLOR;
	float2 Fog				: TEXCOORD0;
};

struct VS_OUT_N_UV_POS                                 
{  
	float4 Pos		: POSITION;
	float2 UV		: TEXCOORD0;
	float3 vPos		: TEXCOORD1;
	float3 vNormal	: TEXCOORD2;
	float2 Fog	: TEXCOORD3;

};

struct VS_OUT_N_UV_POS_NOSHADOW                                 
{  
	float4 Pos		: POSITION;
	float2 UV		: TEXCOORD0;
	float3 vPos		: TEXCOORD1;
	float3 vNormal	: TEXCOORD2;
	float2 Fog		: TEXCOORD3;
};

struct VS_OUT_IR_N_UV
{  
	float4 Pos				: POSITION;
	float2 UV		: TEXCOORD0;
	float3 vNormal	: TEXCOORD1;
	float4 Irradiance	: TEXCOORD2;
	float2 Fog	: TEXCOORD3;

};
struct VS_OUT_UV_LM
{
	float4 Pos				: POSITION;
	float4 UV				: TEXCOORD0;
	float2 Fog			: TEXCOORD1;

};

struct VS_OUT_UV_LM_POS
{
	float4 Pos				: POSITION;
	float4 UV				: TEXCOORD0;
	float3 vPos				: TEXCOORD1;
	float2 Fog				: TEXCOORD2;

};

struct VS_OUT_LM_UV2
{
	float4 Pos				: POSITION;
	float4 UV				: TEXCOORD0;
	float2 LM				: TEXCOORD1;
	float2 Fog				: TEXCOORD2;
};
/*
struct VS_OUT_UV
{
	float4 Pos			: POSITION;
	float2 UV			: TEXCOORD0;
	float2 Fog		: TEXCOORD1;
};
*/
struct VS_OUT_UV_NOPOS
{
	float4 Pos			: POSITION;
	float2 UV			: TEXCOORD0;
};

struct VS_OUT_UV_NOSHADOW
{
	float4 Pos	: POSITION;
	float2 UV	: TEXCOORD0;
	float2 Fog	: TEXCOORD1;
};

struct VS_OUT_UV_P_NOSHADOW
{
	float4 Pos	: POSITION;
	float2 UV	: TEXCOORD0;
	float2 Fog	: TEXCOORD1;
	float3 vPos	: TEXCOORD2;
};

struct VS_OUT_UV
{
	float4 Pos				: POSITION;
	float4 Color			: COLOR;
	float2 UV				: TEXCOORD0;
	float2 Fog				: TEXCOORD1;

};
struct VS_OUT_P_UV
{
	float4 Pos				: POSITION;
	float4 Color			: COLOR;
	float3 vPos				: TEXCOORD0;
	float4 UV				: TEXCOORD1;
	float2 Fog				: TEXCOORD2;

};

struct VS_OUT_P_UV_NOSHADOW
{
	float4 Pos				: POSITION ;
	float3 vPos				: TEXCOORD0;
	float4 UV				: TEXCOORD1;
	float2 Fog				: TEXCOORD2;
};

struct VS_OUT_N_UV_LM_POS
{
	float4 Pos				: POSITION;
	float4 UV				: TEXCOORD0;
	float3 vNormal			: TEXCOORD1;
	float3 vPos				: TEXCOORD2;
	float2 Fog				: TEXCOORD3;

};

struct VS_OUT_UV_NORMAL_TANGENT_BINORMAL
{
	float4 Pos				: POSITION;
	float4 UV				: TEXCOORD0;
	float3 vNormal			: TEXCOORD1;
	float3 vTangent			: TEXCOORD2;
	float3 vBinormal		: TEXCOORD3;
	float3 vPos				: TEXCOORD4;
	float2 Fog			: TEXCOORD5;

};
struct VS_OUT_DECAL_TBN
{
	float4 Pos				: POSITION;
	float4 UV				: TEXCOORD0;
	float2 DecalUV          : TEXCOORD1;
	float3 vNormal			: TEXCOORD2;
	float3 vTangent			: TEXCOORD3;
	float3 vBinormal		: TEXCOORD4;
	float3 vPos				: TEXCOORD5;
	float2	Fog			: TEXCOORD6;
};
struct VS_OUT_DECAL2_TBN
{
	float4 Pos				: POSITION;
	float4 UV				: TEXCOORD0;
	float4 DecalUV          : TEXCOORD1;
	float3 vNormal			: TEXCOORD2;
	float3 vTangent			: TEXCOORD3;
	float3 vBinormal		: TEXCOORD4;
	float3 vPos				: TEXCOORD5;
	float2	Fog			: TEXCOORD6;
};

struct VS_OUT_DECAL
{
	float4 Pos				: POSITION;
	float4 UV				: TEXCOORD0;
	float2 DecalUV          : TEXCOORD1;
	float2 Fog				: TEXCOORD2;
	float3 vPos				: TEXCOORD3;
};

struct VS_OUT_DECAL2
{
	float4 Pos				: POSITION;
	float4 UV				: TEXCOORD0;
	float4 DecalUV          : TEXCOORD1;
	float2 Fog				: TEXCOORD2;
	float3 vPos				: TEXCOORD3;
};

