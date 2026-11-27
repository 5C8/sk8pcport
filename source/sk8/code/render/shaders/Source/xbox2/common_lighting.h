
half4 AdjustLevels(half4 input, half4 level, half4 maxcolor)
{
	return clamp((input - level)*(maxcolor/(maxcolor-level)), 0, maxcolor);
}

sampler lightmap;
sampler lightmapLUTTexture;
float4 monoLightmap_Dot;
float4 LM_Hi_Col  ;
float4 LM_Lo_Col  ;
float4 diffuse_scale;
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

	//half4 lm_val1234  = (lm_val1 + lm_val2 + lm_val3 + lm_val4) *0.25f;
	//return lm_val1234;

	half4 lm_val1234;
	lm_val1234  = lm_val1;
	lm_val1234 += lm_val2;
	lm_val1234 += lm_val3;
	lm_val1234 += lm_val4;

	half lm_val = dot(lm_val1234, monoLightmap_Dot) *0.25;// half4(0.25,0.25,0.25,0.25));

	//	half4 lm_col = lerp(LM_Lo_Col, LM_Hi_Col, lm_val) * diffuse_scale;
	half4 lm_col = tex2D(lightmapLUTTexture, float2(lm_val, 0.5f)) * diffuse_scale;

	//
	lm_col.a =lm_val;
	return lm_col;
}


half4 GetShadowedLightMap(half2 uv, half shadow_val, half shadow_inv_lerp)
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

	//half4 lm_val1234  = (lm_val1 + lm_val2 + lm_val3 + lm_val4) *0.25f;
	//return lm_val1234;

	half4 lm_val1234;
	lm_val1234  = lm_val1;
	lm_val1234 += lm_val2;
	lm_val1234 += lm_val3;
	lm_val1234 += lm_val4;

	half lm_val = dot(lm_val1234, monoLightmap_Dot) *0.25;// half4(0.25,0.25,0.25,0.25));

	half lm_shadow_val = min(lm_val, shadow_val*0.5f);

	lm_val = lerp(lm_shadow_val, lm_val, shadow_inv_lerp);

	//	half4 lm_col = lerp(LM_Lo_Col, LM_Hi_Col, lm_val) * diffuse_scale;
	half4 lm_col = tex2D(lightmapLUTTexture, float2(lm_val, 0.5f)) * diffuse_scale;

	lm_col.a =lm_val;
	return lm_col;
}

half4 GetShadowedLightMap_Singletap(half2 uv, half shadow_val, half shadow_inv_lerp)
{
	//	return tex2D( lightmap, uv);
	half4 lm_val1;
	asm
	{
		tfetch2D lm_val1, uv.xy, lightmap 

	};

	half lm_val = dot(lm_val1, monoLightmap_Dot) ;
	half lm_shadow_val = min(lm_val, shadow_val*0.5f);
	lm_val = lerp(lm_shadow_val, lm_val, shadow_inv_lerp);

	half4 lm_col = tex2D(lightmapLUTTexture, float2(lm_val, 0.5f)) * diffuse_scale;
	lm_col.a =lm_val;
	return lm_col;
}


float4 GetLightMap_SingleTap(float2 uv)
{
	//	return tex2D( lightmap, uv);
	float4 lm_val1, lm_val2, lm_val3, lm_val4;
	asm
	{
			tfetch2D lm_val1, uv.xy, lightmap 

	};
	half lm_val = dot(lm_val1, monoLightmap_Dot);
	half4 lm_col = tex2D(lightmapLUTTexture, float2(lm_val.x, 0.5f)) * diffuse_scale;
	lm_col.a =lm_val;
	return lm_col;

}


float4 normal_map_brightness;

half HackDiffuse_NDotL(half3 N, half shadow)
{
	half3 ldir = normalize(half3(normal_map_brightness.x, normal_map_brightness.x, 1));
	half scale = saturate( (shadow - normal_map_brightness.y) * normal_map_brightness.z) * normal_map_brightness.w;
	return scale * dot(ldir, N);
}
half4 CalculateIrradiance(half4 N, float4 irradiance[9])
{
	half4	i = irradiance[0];

	i += irradiance[1] * N.x;
	i += irradiance[2] * N.y;
	i += irradiance[3] * N.z;
	i += irradiance[4] * (N.x * N.z);
	i += irradiance[5] * (N.z * N.y);
	i += irradiance[6] * (N.y * N.x);
	i += irradiance[7] * (3.0f * N.z * N.z - 1.0f);
	i += irradiance[8] * (N.x * N.x - N.y * N.y);

	return i;
}

// ward anisotropic specular equation
half ward_anisotropic(half3 normal, half3 viewdir, half3 lightdir, half3 udir, half3 vdir, half spread_u, half spread_v)
{
	// H -> half vector
	// N -> normal
	// E -> viewdir
	// L -> lightdir
	// ax -> spread on x
	// ay -> spread on y
	// X -> u direction (tangent)
	// Y -> v direction (binormal)
	//	                                            2          2
	//                                    ((H.X)/ax) + ((H.Y)/ay)
	//	         1          1         -2 -----------------------
	//	---------------- ----------- e        1 + (H.N)
	//	sqrt((N.L)(N.E)) 4 pi ax ay
	
	half dotNE = dot(normal, viewdir);
	half dotNL = dot(normal, lightdir);
	half ax = 1.0 / spread_u;
	half ay = 1.0 / spread_v;
	half3 H = normalize(lightdir + viewdir);
	half dotHN = dot(H, normal);
	half expu = dot(H, udir)/ax;
	half expv = dot(H, vdir)/ay;
	expu = expu * expu;
	expv = expv * expv;
// 4*pi = 12.566370614359172953850573533118
	return 1/(sqrt(dotNL*dotNE)*12.566370614359172953850573533118*ax*ay)*exp(-2*(expu+expv)/(1 + dotHN));
}
half heidrich_sidel_anisotropic(half3 normal, half3 viewdir, half3 lightdir, half3 tangent, half power)
{
	// L -> light direction
	// V -> view direction
	// T -> anisotropy direction
	//                                             n
	//kspec = [sin(L,T)sin(V,T) - cos(L,T)cos(V,T)]
	half cosLT = dot(lightdir, tangent);
	half sinLT = sqrt(1-cosLT*cosLT);
	half cosVT = dot(viewdir, tangent);
	half sinVT = sqrt(1-cosVT*cosVT);

	return pow(max(0, sinLT*sinVT-cosLT*cosVT), power);
}
// ward anisotropic specular equation with fresnel index
half ward_anisotropic1(half3 normal, half3 viewdir, half3 lightdir, half3 udir, half3 vdir, half spread_u, half spread_v, half roughness, half fresnelindex)
{
	// H -> half vector
	// N -> normal
	// E -> viewdir
	// L -> lightdir
	// ax ->roughness / spread on x 
	// ay ->roughness / spread on y
	// X -> u direction (tangent)
	// Y -> v direction (binormal)
	//	                                            2          2
	//                                    ((H.X)/ax) + ((H.Y)/ay)
	//	         1          1         -2 -----------------------
	//	---------------- ----------- e        1 + (H.N)
	//	sqrt((N.L)(N.E)) 4 pi ax ay

	half3 halfway = normalize(lightdir + viewdir);

	half dotEH = dot(viewdir, halfway);
	half dotNE = dot(normal, viewdir);
	half dotNL = dot(normal, lightdir);
	half dotNH = dot(halfway, normal);


	half dotHX = dot(halfway, normalize(udir));
	half dotHY = dot(halfway, normalize(vdir));

	half ax = roughness/spread_u * 2;
	half ay = roughness/spread_v * 2;

	half g = sqrt(fresnelindex * fresnelindex + dotEH * dotEH - 1.0f);
	half GMinusC = g - dotEH; 
	half GPlusC = g + dotEH;

	half num = dotEH * GPlusC - 1.0f;
	half den = dotEH * GMinusC + 1.0f;

	half fresnelfactor = 0.5f*((GMinusC * GMinusC) / (GPlusC * GPlusC)) * (1.0f + (num * num) / (den * den));
	// 4*pi = 12.566370614359172953850573533118

	half expfactor = exp(-2*(dotHX*dotHX/(ax*ax)+dotHY*dotHY/(ay*ay))/(1+dotNH));
	return (fresnelfactor*expfactor/(sqrt(dotNL*dotNE)*4*3.14*ax*ay));
}
half blinn_specular(half3 normal, half3 viewdir, half3 lightdir, half power)
{
	half3  H = normalize(lightdir + viewdir);
	return pow(max(0, dot(normal, H)), power );
}

half fresnelCalc(half3 normal, half3 eyeVec, half fresExp)
{
	return pow(1-abs(dot(normal, eyeVec)), fresExp);
	//return ((1-clamp(dot(eyeVec, normalize(normal)),0,1))*2.5+0.2);
}

