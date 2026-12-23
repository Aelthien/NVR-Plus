// Image space shadows shader for Oblivion Reloaded

float4x4 TESR_WorldTransform;
float4x4 TESR_WorldViewProjectionTransform;
float4x4 TESR_ViewTransform;
float4x4 TESR_ProjectionTransform;
float4x4 TESR_ShadowCameraToLightTransformNear;
float4x4 TESR_ShadowCameraToLightTransformMiddle;
float4x4 TESR_ShadowCameraToLightTransformFar;
float4x4 TESR_ShadowCameraToLightTransformLod;
float4 TESR_CameraPosition;
float4 TESR_WaterSettings;
float4 TESR_ShadowData; // x: quality, y: darkness, z: nearmap resolution, w: farmap resolution
float4 TESR_SunAmount;
float4 TESR_FogColor;
float4 TESR_ShadowFade;
float4 TESR_ReciprocalResolution; //inverse of shadow map resolution
float4 TESR_ShadowRadius; // radius of the 4 cascades
float4 TESR_FogDistance; // x: fog start, y: fog end, z: weather percentage, w: sun glare

sampler2D TESR_RenderedBuffer : register(s0) = sampler_state { ADDRESSU = CLAMP; ADDRESSV = CLAMP; MAGFILTER = LINEAR; MINFILTER = LINEAR; MIPFILTER = LINEAR; };
sampler2D TESR_DepthBuffer : register(s1) = sampler_state { ADDRESSU = CLAMP; ADDRESSV = CLAMP; MAGFILTER = POINT; MINFILTER = POINT; MIPFILTER = NONE; };
sampler2D TESR_ShadowMapBufferNear : register(s2) = sampler_state { ADDRESSU = CLAMP; ADDRESSV = CLAMP; MAGFILTER = LINEAR; MINFILTER = ANISOTROPIC; MIPFILTER = LINEAR; };
sampler2D TESR_ShadowMapBufferMiddle : register(s3) = sampler_state { ADDRESSU = CLAMP; ADDRESSV = CLAMP; MAGFILTER = LINEAR; MINFILTER = ANISOTROPIC; MIPFILTER = LINEAR; };
sampler2D TESR_ShadowMapBufferFar : register(s4) = sampler_state { ADDRESSU = CLAMP; ADDRESSV = CLAMP; MAGFILTER = LINEAR; MINFILTER = ANISOTROPIC; MIPFILTER = LINEAR; };
sampler2D TESR_ShadowMapBufferLod : register(s5) = sampler_state { ADDRESSU = CLAMP; ADDRESSV = CLAMP; MAGFILTER = LINEAR; MINFILTER = ANISOTROPIC; MIPFILTER = LINEAR; };
sampler2D TESR_SourceBuffer : register(s6) = sampler_state { ADDRESSU = CLAMP; ADDRESSV = CLAMP; MAGFILTER = LINEAR; MINFILTER = LINEAR; MIPFILTER = LINEAR; };

float4 TESR_FocusOffset;
float4 TESR_ShadowDirection;
float4 TESR_ClassicDepth; // device depth to canonical camera clip depth
#define TESR_WORLD_RAYS
#include "../Includes/Depth.hlsl"
static const float DARKNESS = TESR_ShadowData.y;
static const float MIN_VARIANCE = 0.000005;
static const float BLEED_CORRECTION = 0.4;

struct VSOUT
{
	float4 vertPos : POSITION;
	float4 normal : TEXCOORD1;
	float2 UVCoord : TEXCOORD0;
};

struct VSIN
{
	float4 vertPos : POSITION0;
	float2 UVCoord : TEXCOORD0;
};

VSOUT FrameVS(VSIN IN)
{
	VSOUT OUT = (VSOUT)0.0f;
	OUT.vertPos = IN.vertPos;
	OUT.UVCoord = IN.UVCoord;
	return OUT;
}

float linstep(float low, float high, float t)
{
	// clamped linear interpolation
	return clamp((t - low)/(high-low), 0.0f, 1.0f);
}

float4 ChebyshevUpperBound(float2 moments, float distance)
{
	// get traditional shadow value
	float p = (moments.x > distance); //0: in shadow, 1: in light

	// Compute variance.    
	float Variance = moments.y - moments.x * moments.x;
	// The original variance floor softens a 26214-unit light range over ~59 units.
	// Keep contact shadows visible at Classic scale (~8 units), with a small receiver bias.
	Variance = max(Variance, TESR_ProjectionData.x ? 1.0e-7 : MIN_VARIANCE);

	// Compute the Chebyshev upper bound.
	float d = distance - moments.x;
	float p_max = linstep(BLEED_CORRECTION, 1.0, Variance / (Variance + d*d));
	return max(p, p_max);
}

float4 ScreenCoordToTexCoord(float4 coord){
	// apply perspective and convert from -1/1 (perspective division) to range to 0/1 (shadowMap range);
	coord.xyz /= coord.w;
	coord.x = coord.x * 0.5f + 0.5f;
	coord.y = coord.y * -0.5f + 0.5f;

	return coord;
}

// Exponential Soft Shadow Maps
float GetLightAmountValueESSM(sampler2D shadowBuffer, float4x4 lightTransform, float4 coord){
	float4 LightSpaceCoord = ScreenCoordToTexCoord(mul(coord, lightTransform));

	float4 depth = tex2D(shadowBuffer, LightSpaceCoord.xy).x;
	return exp(-80 * LightSpaceCoord.z) * depth;
}

// Exponential Shadow Maps
float GetLightAmountValueESM(sampler2D shadowBuffer, float4x4 lightTransform, float4 coord){
	float4 LightSpaceCoord = ScreenCoordToTexCoord(mul(coord, lightTransform));

	float4 depth = tex2D(shadowBuffer, LightSpaceCoord.xy).x;
	return exp(-500 * (LightSpaceCoord.z - depth));
}

float GetLightAmountValueVSM(sampler2D shadowBuffer, float4x4 lightTransform, float4 coord)
{
	//returns wether the coordinates are in shadow (0), light (1) or penumbra.
	float4 LightSpaceCoord = ScreenCoordToTexCoord(mul(coord, lightTransform));

	float2 Moments = tex2D(shadowBuffer, LightSpaceCoord.xy).xy;
	return ChebyshevUpperBound(Moments, LightSpaceCoord.z - (TESR_ProjectionData.x ? 0.00008 : 0.0));
}

// returns a value from 0 to 1 based on the positions of a value between a min/max 
float invLerp(float from, float to, float value){
  return (value - from) / (to - from);
}

float fogCoeff(float depth){
	return clamp(invLerp(TESR_FogDistance.x, TESR_FogDistance.y, depth), 0.0, 1.0) / max(TESR_FogDistance.z, 0.001);
}

float GetLightAmountValue(sampler2D shadowBuffer, float4x4 lightTransform, float4 coord){
	// Quality : shadow technique
	// 0: disabled
	// 1: VSM
	// 2: simple ESM
	// 3: filtered ESM

	if (TESR_ShadowData.w == 1.0f){
		return GetLightAmountValueVSM(shadowBuffer, lightTransform, coord);
	} else if (TESR_ShadowData.w == 2.0f){
		return GetLightAmountValueESM(shadowBuffer, lightTransform, coord);
	} else if (TESR_ShadowData.w == 3.0f){
		return GetLightAmountValueESSM(shadowBuffer, lightTransform, coord);
	}else {
		return 1.0f;
	}
}

float GetLightAmount(float4 coord, float depth)
{
	float fog = fogCoeff(depth);
	float shadow;
	float blendArea = 0.8;
	float blend;

	// check distance to detect far or near shadows, only apply fog to far map
	if (depth < TESR_ShadowRadius.x * blendArea){
		return GetLightAmountValue(TESR_ShadowMapBufferNear, TESR_ShadowCameraToLightTransformNear, coord);
	}

	// blend cascade seam
	if (depth < TESR_ShadowRadius.x){
		blend = invLerp(blendArea * TESR_ShadowRadius.x, TESR_ShadowRadius.x, depth);
		shadow = (1-blend) * GetLightAmountValue(TESR_ShadowMapBufferNear, TESR_ShadowCameraToLightTransformNear, coord);
		shadow += blend * GetLightAmountValue(TESR_ShadowMapBufferMiddle, TESR_ShadowCameraToLightTransformMiddle, coord);
		return shadow;
	}

	if (depth < TESR_ShadowRadius.y * blendArea){
		return GetLightAmountValue(TESR_ShadowMapBufferMiddle, TESR_ShadowCameraToLightTransformMiddle, coord);
	}

	// blend cascade seam
	if (depth < TESR_ShadowRadius.y){
		blend = invLerp(blendArea * TESR_ShadowRadius.y, TESR_ShadowRadius.y, depth);
		shadow = (1- blend) * GetLightAmountValue(TESR_ShadowMapBufferMiddle, TESR_ShadowCameraToLightTransformMiddle, coord);
		shadow += blend * GetLightAmountValue(TESR_ShadowMapBufferFar, TESR_ShadowCameraToLightTransformFar, coord);
		return shadow;
	}


	if (depth < TESR_ShadowRadius.z * blendArea){
		return GetLightAmountValue(TESR_ShadowMapBufferFar, TESR_ShadowCameraToLightTransformFar, coord);// * fog;
	}

	// blend cascade seam
	if (depth < TESR_ShadowRadius.z){
		blend = invLerp(blendArea * TESR_ShadowRadius.z, TESR_ShadowRadius.z, depth);
		shadow = (1-blend) * GetLightAmountValue(TESR_ShadowMapBufferFar, TESR_ShadowCameraToLightTransformFar, coord);
		shadow += blend * GetLightAmountValue(TESR_ShadowMapBufferLod, TESR_ShadowCameraToLightTransformLod, coord);
		return shadow;
	}

	if (depth < TESR_ShadowRadius.w){
		blend = invLerp(TESR_ShadowRadius.z, TESR_ShadowRadius.w, depth);
		return lerp(GetLightAmountValue(TESR_ShadowMapBufferLod, TESR_ShadowCameraToLightTransformLod, coord), 1.0f, blend);// * fog;
	}

	return 1.0;
}


float4 Desaturate(float4 input)
{
	float greyscale = input.r * 0.3f + input.g * 0.59f +input.b * 0.11f;
	return float4(greyscale, greyscale, greyscale, input.a);
}


float CameraClipDepth(float raw)
{
	return TESR_ClassicDepth.w ? raw * TESR_ClassicDepth.x + TESR_ClassicDepth.y : raw;
}

// Trace toward the light in the orthographic image for small visible casters.
// All comparisons are in forward camera units, including on reversed-Z devices.
float VisibleLight(float2 uv, float viewZ)
{
	float3 direction = mul(TESR_ShadowDirection.xyz, (float3x3)TESR_ViewTransform);
	float2 delta = direction.xy * TESR_ProjectionTransform._11_22 * float2(0.5, -0.5);
	float shade = 0;
	[loop] for (int i = 1; i <= 48; ++i) {
		float travel = i * (3.0 + 0.075 * i);
		float2 sampleUV = uv + travel * delta;
		if (any(sampleUV < 0) || any(sampleUV > 1)) break;
		float raw = tex2Dlod(TESR_DepthBuffer, float4(sampleUV, 0, 0)).x;
		float surface = nearZ + CameraClipDepth(raw) * depthRange;
		float gap = viewZ + travel * direction.z - surface;
		float hit = smoothstep(4, 9, gap) * (1 - smoothstep(44, 80, gap));
		shade = max(shade, hit * (1 - smoothstep(180, 316, travel)));
		if (shade > 0.99) break;
	}
	return 1 - 0.72 * shade;
}

float4 Shadow(VSOUT IN) : COLOR0
{
	// returns a shadow value from darkness setting value (full shadow) 
	// to 1 (full light) using variance maps algorithm

	float Shadow = 1.0f;
	float rawDepth = tex2D(TESR_DepthBuffer, IN.UVCoord).x;
	float mapLight = 1.0;
	float clipDepth = TESR_ProjectionData.x ? CameraClipDepth(rawDepth) : rawDepth;
	float depth = TESR_ProjectionData.x ? nearZ + clipDepth * depthRange : readDepth(IN.UVCoord);
	float viewDepth = depth;
	float3 camera_vector = toWorld(IN.UVCoord, depth);
	float4 world_pos = float4(TESR_CameraPosition.xyz + camera_vector, 1.0f);

	// check if surface is above water
	if (world_pos.z > TESR_WaterSettings.x && clipDepth < 1.0 && clipDepth >= 0.0) {
		float4 pos = mul(world_pos, TESR_WorldViewProjectionTransform);

		if (TESR_ProjectionData.x) {
			// Use the original clip coordinates to avoid round-tripping large world positions.
			pos = float4(IN.UVCoord * float2(2, -2) + float2(-1, 1), clipDepth, 1);
			depth = length(camera_vector - TESR_FocusOffset.xyz);
		}
		mapLight = saturate(GetLightAmount(pos, depth));
		Shadow = mapLight;
		if (TESR_ProjectionData.x && TESR_ShadowData.w > 0 && TESR_ShadowDirection.z > 0 && depth < TESR_ShadowRadius.w)
			Shadow = min(Shadow, VisibleLight(IN.UVCoord, viewDepth));

		// fade shadows to light when sun is low
		if (TESR_ShadowFade.x > 0.0f) 
			Shadow = lerp(Shadow, 1.0f, TESR_ShadowFade.x);

		// calculate fog impact
		float fog = fogCoeff(depth);
		float fogColor = Desaturate(TESR_FogColor).x;
		float darkness = clamp(lerp(DARKNESS, TESR_FogColor.x, fog), DARKNESS, 1.0);

		// brighten shadow value from 0 to darkness from config value
		Shadow = lerp(darkness, 1.0f, Shadow);
	}
	// Only red is composited. Green and blue expose depth and map coverage for the one-time check.
	return float4(Shadow, rawDepth, mapLight, tex2D(TESR_ShadowMapBufferNear, IN.UVCoord).x);
}

float4 alphaBlend(float4 base, float4 blend)
{
	return base*base.a +(1-base.a)*blend;
}

// photoshop overlay blend mode code from https://www.ryanjuckett.com/photoshop-blend-modes-in-hlsl/
float BlendMode_Overlay(float base, float blend)
{
	return (base <= 0.5f) ? 2.0f*base*blend : 1.0f - 2.0f*(1.0f-base)*(1.0f-blend);
}

float4 BlendMode_Overlay(float4 base, float4 blend)
{
	float4 result = float4(0,0,0,0);
	result.r = BlendMode_Overlay(base.r, blend.r);
	result.g = BlendMode_Overlay(base.g, blend.g);
	result.b = BlendMode_Overlay(base.b, blend.b);
	result.a = blend.a;

	return alphaBlend(result, base);
}

float4 CombineShadow( VSOUT IN ) : COLOR0 
{
	// combine Shadow pass and source using an overlay mode + alpha blending
	float4 color = tex2D(TESR_SourceBuffer, IN.UVCoord);
	color.a = 1.0f;
	float shadow = 1.0f - tex2D(TESR_RenderedBuffer, IN.UVCoord).r;
	float4 shadowColor = float4(color.rgb, shadow);

	return BlendMode_Overlay(color, Desaturate(shadowColor));
}

float4 SimpleCombineShadow (VSOUT IN) : COLOR0 
{
	// old style multiply blending (for testing)
	float4 color = tex2D(TESR_SourceBuffer, IN.UVCoord);

	return tex2D(TESR_RenderedBuffer, IN.UVCoord).r * color; 
}

technique {

	pass {
		ZEnable = FALSE;
		ZWriteEnable = FALSE;
		AlphaTestEnable = FALSE;
		AlphaBlendEnable = FALSE;
		CullMode = NONE;
		ColorWriteEnable = 15;
		SRGBWriteEnable = FALSE;
		VertexShader = compile vs_3_0 FrameVS();
		PixelShader = compile ps_3_0 Shadow();
	}

//	pass {
//		VertexShader = compile vs_3_0 FrameVS();
//		PixelShader = compile ps_3_0 CombineShadow();
//	}

	pass {
		VertexShader = compile vs_3_0 FrameVS();
	 	PixelShader = compile ps_3_0 SimpleCombineShadow();
	}

}
