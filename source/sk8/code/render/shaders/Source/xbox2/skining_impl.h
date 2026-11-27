float4x4	matWorld			: register(c220);
float4		boneArray[61*3]		: register(c19);

float4		vtx_offset;

// OLD
/*
half4x3 GetSkinMatrix(half4 weights, half4 indices)
{
	half4 indices3 = indices*3;

	weights.w = 1.0f - ( weights.x+weights.y+weights.z);

	half4 skinVector0 = weights.x * boneArray[indices3.x] +  
						weights.y * boneArray[indices3.y] + 
						weights.z * boneArray[indices3.z] + 
						weights.w * boneArray[indices3.w];

	half4 skinVector1 = weights.x * boneArray[indices3.x+1] +  
						weights.y * boneArray[indices3.y+1] + 
						weights.z * boneArray[indices3.z+1] + 
						weights.w * boneArray[indices3.w+1];

	half4 skinVector2 = weights.x * boneArray[indices3.x+2] +  
						weights.y * boneArray[indices3.y+2] + 
						weights.z * boneArray[indices3.z+2] + 
						weights.w * boneArray[indices3.w+2];

	half3x4	skinMatrix = half3x4(	skinVector0,
									skinVector1,
									skinVector2);

	return transpose(skinMatrix);	 	
}
*/

half4x3 GetSkinMatrix_Single(half index)
{
	half index3 = index*3;
	half3x4	skinMatrix = half3x4(	boneArray[index3],
									boneArray[index3+1],
									boneArray[index3+2]);  

	return transpose(skinMatrix);
}



void GetSkinMatrix_4(float4 weights, float4 indices, out float4 row0, out float4 row1, out float4 row2)
{
	float4 indices3 = indices*3;

	if (vtx_offset.y != 0.0f)
	{
		weights /= 255.0f; // this is for normalization of the UBYTE4 weight format. Need to remove this if not using this format
	}
	weights.w = 1.0f - dot(float3(1,1,1), weights.xyz);

	row0  =  weights.x * boneArray[indices3.x];
	row1  =  weights.x * boneArray[indices3.x+1];
	row2  =  weights.x * boneArray[indices3.x+2];

	row0 +=  weights.y * boneArray[indices3.y];
	row1 +=  weights.y * boneArray[indices3.y+1];
	row2 +=  weights.y * boneArray[indices3.y+2];

	row0 +=  weights.z * boneArray[indices3.z];
	row1 +=  weights.z * boneArray[indices3.z+1];
	row2 +=  weights.z * boneArray[indices3.z+2];

	row0 +=  weights.w * boneArray[indices3.w];
	row1 +=  weights.w * boneArray[indices3.w+1];
	row2 +=  weights.w * boneArray[indices3.w+2];
}

float3 OffsetPos(float3 inPos)
{
	return ((inPos * vtx_offset.w) + vtx_offset.xyz);
}