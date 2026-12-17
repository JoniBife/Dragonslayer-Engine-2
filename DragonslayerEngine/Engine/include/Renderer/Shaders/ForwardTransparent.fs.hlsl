#include "NRI.hlsl"

struct Attributes
{
    float4 Position   : SV_Position;
    float3 Normal     : TEXCOORD0;
    float4 PositionWS : TEXCOORD1;
    float3 PositionLS : TEXCOORD2;
    float4 Color      : TEXCOORD3;
    uint EntityID     : TEXCOORD4;
};

NRI_RESOURCE(cbuffer, Global, b, 0, 0)
{
    row_major float4x4 gViewToClip;
    row_major float4x4 gLightViewToClip;
    float3 gCameraPos;
    float gPadding;
    float3 gLightDir; // Direction the directional light travels in (normalised), rotates over time
    float gLightPadding;
};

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

struct PSOutput {
    float4 Color : SV_Target0;
#if WITH_EDITOR
    uint EntityID : SV_Target1;
#endif
};

PSOutput main(in Attributes input, bool isFrontFace : SV_IsFrontFace)
{
    float3 lightDir = gLightDir;

    float3 shadingNormal = isFrontFace ? input.Normal : -input.Normal;
    float diff = dot(shadingNormal, normalize(-lightDir)) * .5;

    float3 color = (input.Color * diff + input.Color * .5).xyz;
    color = lerp(color, float3(0.0, 0.0, 0.0), LayeredWorldGridMask(input.PositionLS, input.Normal));

    // Gamma correction
    color = pow(abs(color), .4545);

    PSOutput output;
    output.Color = float4(color, input.Color.w);
#if WITH_EDITOR
    output.EntityID = input.EntityID;
#endif
    return output;

}
