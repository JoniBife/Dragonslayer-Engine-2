#include "NRI.hlsl"
#include "PixelLighting.hlsl"

struct Attributes
{
    float4 Position   : SV_Position;
    float3 Normal     : TEXCOORD0;
    float4 PositionWS : TEXCOORD1;
    float3 PositionLS : TEXCOORD2;
    float4 Color      : TEXCOORD3;
    uint EntityID     : TEXCOORD4;
    nointerpolation uint PixelLit          : TEXCOORD5;
    float3 LocalPos                        : TEXCOORD6;
    nointerpolation float3 ObjectCenterWS  : TEXCOORD7;
    nointerpolation float3 NormalRow0      : TEXCOORD8;
    nointerpolation float3 NormalRow1      : TEXCOORD9;
    nointerpolation float3 NormalRow2      : TEXCOORD10;
};

NRI_RESOURCE(cbuffer, Global, b, 0, 0)
{
    row_major float4x4 gViewToClip;
    row_major float4x4 gLightViewToClip;
    float3 gCameraPos;
    float gPadding;
    float3 gLightDir; // Direction the directional light travels in (normalised), rotates over time
    float gLightPadding;
    int gLightBands;     // Pixel lighting diffuse steps, set from the PixelLightingSettings component
    int gSpecularBands;  // Pixel lighting specular steps, set from the PixelLightingSettings component
    int gPixelateShadows; // Snap shadow lookups of regular surfaces to a world-space texel grid
    float gShadowTexelSize; // World size of one shadow texel
};

NRI_RESOURCE(SamplerState, gLinearClamp, s, 0, 1);
NRI_RESOURCE(Texture2D<float>, gShadowMap, t, 0, 1);

float WorldGridMask(float3 position, float3 normal, float cellSize, float lineWidth)
{
    float3 coord = position / cellSize;
    float3 d = abs(frac(coord - 0.5) - 0.5);
    float3 fw = max(fwidth(coord) * lineWidth, 1e-5);
    float3 line3 = 1.0 - smoothstep(float3(0,0,0), fw, d);

    float3 w = abs(normalize(normal));
    float gx = max(line3.y, line3.z) * w.x;
    float gy = max(line3.x, line3.z) * w.y;
    float gz = max(line3.x, line3.y) * w.z;
    return saturate(gx + gy + gz);
}

float LayeredWorldGridMask(float3 position, float3 normal)
{
    return max(WorldGridMask(position, normal, 4., 2.) * .3, WorldGridMask(position, normal, 1., 1.5) * .1);
}

#define USE_PCF

float SampleShadowMap(float4 positionWS, float3 normal) {

    float4 positionLS = mul(gLightViewToClip, positionWS);

    float3 shadowMapUV = positionLS.xyz;
    shadowMapUV.y = -positionLS.y*.5 + .5;
    shadowMapUV.x =  positionLS.x*.5 + .5;

    float currentPixelDepth = shadowMapUV.z;

    if (currentPixelDepth > 1.) {
        return 0.;
    }

    float3 lightDir = gLightDir;

    float bias = max(0.005 * (1.0 - dot(normal, lightDir)), 0.0005);
    bias = 0.001f;

#ifndef USE_PCF

    float depthInShadowMap = gShadowMap.Sample(gLinearClamp, shadowMapUV.xy).r;
    if (currentPixelDepth - bias > depthInShadowMap) {
        return 1.;
    }

    return 0.;

#else
    float shadow = 0.0;
    float texelSize = 1.0 / 4096;

    [unroll(9)]
    for (int x = -1; x <= 1; x++) {
        for (int y = -1; y <= 1; y++) {
            float pcfDepth = gShadowMap.SampleLevel(gLinearClamp, shadowMapUV.xy + float2(x, y) * texelSize, 0).r;
            shadow += currentPixelDepth - bias > pcfDepth ? 1.0 : 0.0;
        }
    }

    shadow /= 9.;

    return shadow;
#endif
}

struct PSOutput {
    float4 Color : SV_Target0;
#if WITH_EDITOR
    uint EntityID : SV_Target1;
#endif
};

[earlydepthstencil]
PSOutput main(in Attributes input)
{
    float3 lightDir = gLightDir;

    float3 color;

    if (input.PixelLit != 0u) {
        // Per-texel lighting: one flat shade per texel, shadow sampled at the texel centre too
        float3 texelCenterWS, texelNormalWS, lit, ambient;
        PL_ShadeTexel(
            input.LocalPos,
            input.NormalRow0, input.NormalRow1, input.NormalRow2,
            input.ObjectCenterWS,
            input.PositionWS.xyz,
            input.Color.xyz,
            gCameraPos,
            lightDir,
            gLightBands,
            gSpecularBands,
            texelCenterWS, texelNormalWS, lit, ambient);

        float shadow = SampleShadowMap(float4(texelCenterWS, 1.), texelNormalWS);
        color = ambient + lit * (1. - shadow * PL_SHADOW_STRENGTH);
    } else {
        float diff = dot(input.Normal, normalize(-lightDir)) * .5;

        float4 shadowPositionWS = input.PositionWS;
        if (gPixelateShadows != 0) {
            // One shadow value per world-space texel, so cast shadows get the same pixelated edges
            shadowPositionWS.xyz = PL_SnapToWorldTexel(input.PositionWS.xyz, input.Normal, gShadowTexelSize);
        }
        float shadow = SampleShadowMap(shadowPositionWS, input.Normal);

        color = (input.Color * diff + input.Color * .5).xyz * (1. - shadow * .5);

        color = lerp(color, float3(0.0, 0.0, 0.0), LayeredWorldGridMask(input.PositionLS, input.Normal));
    }

    // Gamma correction
    color = pow(abs(color), .4545);

    PSOutput output;
    output.Color = float4(color, 1.);
#if WITH_EDITOR
    output.EntityID = input.EntityID;
#endif
    return output;
}
