// Bindless forward VS. Reads per-instance data from a StructuredBuffer indexed by
// SV_StartInstanceLocation (NRI_BASE_INSTANCE). The pipeline layout has
// PipelineLayoutBits::ENABLE_DRAW_PARAMETERS_EMULATION set, and we opt into the
// matching shader-side emulation so we work on SM 6.6/6.7 without needing SM 6.8.
#define NRI_ENABLE_DRAW_PARAMETERS_EMULATION
#include "NRI.hlsl"
#include "Instance.hlsl"

struct Input
{
    float3 Position : POSITION;
    float3 Normal : NORMAL;
};

struct Attributes
{
    float4 Position   : SV_Position;
    float3 Normal     : TEXCOORD0;
    float4 PositionWS : TEXCOORD1;
    float3 PositionLS : TEXCOORD2;
    float4 Color      : TEXCOORD3;
    uint EntityID     : TEXCOORD4;
    // Pixel lighting experiment (see PixelLighting.hlsl). Appended after the existing outputs so
    // the other pixel shaders that read a prefix of this struct keep working unchanged.
    nointerpolation uint PixelLit          : TEXCOORD5;
    float3 LocalPos                        : TEXCOORD6;
    nointerpolation float3 ObjectCenterWS  : TEXCOORD7;
    nointerpolation float3 NormalRow0      : TEXCOORD8;
    nointerpolation float3 NormalRow1      : TEXCOORD9;
    nointerpolation float3 NormalRow2      : TEXCOORD10;
};

// Pixel lighting experiment: every Sphere primitive (meshID 2) is shaded per texel.
// Set to 0 to go back to the regular forward shading everywhere.
#define DS_PIXEL_LIT_SPHERES 1
#define DS_SPHERE_MESH_ID 2

#ifndef NRI_DXBC

NRI_RESOURCE(cbuffer, Global, b, 0, 0)
{
    row_major float4x4 gViewToClip;
    row_major float4x4 gLightViewToClip;
    float3 gCameraPos;
    float gPadding;
};

NRI_RESOURCE(StructuredBuffer<Instance>, gInstances, t, 0, 0);

NRI_ENABLE_DRAW_PARAMETERS;

float3 GetMatrixScale(float4x4 m)
{
    return float3(length(m[0].xyz), length(m[1].xyz), length(m[2].xyz));
}

Attributes main(in Input input, NRI_DECLARE_DRAW_PARAMETERS)
{
    Attributes output;

    // Use NRI_INSTANCE_ID_OFFSET = baseInstance + SV_InstanceID so the shader works equally
    // well for non-instanced draws (one CmdDrawIndexed per instance) and CPU-instanced draws
    // (one CmdDrawIndexed per mesh, instanceCount = N, firstInstance = run start).
    const Instance inst = gInstances[NRI_INSTANCE_ID_OFFSET];

    output.PositionWS = mul(inst.modelMatrix, float4(input.Position, 1));
    output.PositionLS = GetMatrixScale(inst.modelMatrix) * input.Position;
    output.Position = mul(gViewToClip, output.PositionWS);
    output.Normal = normalize(mul(inst.normalMatrix, float4(input.Normal, 1)).xyz);
    output.Color = inst.color;
    output.EntityID = inst.entityID; // TODO @Review should this be here even if not in editor?

    output.PixelLit = (DS_PIXEL_LIT_SPHERES && inst.meshID == DS_SPHERE_MESH_ID) ? 1u : 0u;
    output.LocalPos = input.Position;
    output.ObjectCenterWS = mul(inst.modelMatrix, float4(0, 0, 0, 1)).xyz;
    output.NormalRow0 = inst.normalMatrix[0].xyz;
    output.NormalRow1 = inst.normalMatrix[1].xyz;
    output.NormalRow2 = inst.normalMatrix[2].xyz;

    return output;
}

#else

// DXBC (SM 5.x) has no structured-buffer indexing via SV_StartInstanceLocation in this layout.
// Build skips the bindless body so .dxbc still compiles; D3D11 path is unused for this renderer.
Attributes main(in Input input)
{
    Attributes output = (Attributes)0;
    return output;
}

#endif
