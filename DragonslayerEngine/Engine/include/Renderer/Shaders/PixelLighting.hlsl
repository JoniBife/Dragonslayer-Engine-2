// Per-texel ("pixel art") lighting experiment.
//
// Idea: instead of lighting every screen pixel with a smoothly interpolated normal, every
// lighting input (normal, position, view vector, shadow lookup) is snapped to the centre of
// the texel it falls in. Every texel therefore gets exactly one flat shade, which gives the
// crunchy, hand-painted look of low-res textured 3D models while still reacting to real lights.
//
// For now this only targets the built-in sphere primitive, whose surface can be parameterised
// analytically (equirectangular UVs), so no mesh UVs or texture bindings are required yet.
// The surface is a single flat colour; each texel behaves like its own flat face whose
// normal points straight out of the sphere at the texel centre.

#ifndef PIXEL_LIGHTING_HLSL
#define PIXEL_LIGHTING_HLSL

// Band counts (diffuse / specular quantisation) come from the PixelLightingSettings component.
// ---- Tweakables -------------------------------------------------------------------------------
#define PL_TEXELS_U        64      // texels around the equator
#define PL_TEXELS_V        32      // texels from pole to pole
#define PL_ROUGHNESS       0.45    // single roughness for the whole surface (0 = mirror, 1 = matte)
#define PL_AMBIENT         0.28
#define PL_SHADOW_STRENGTH 0.6
// -----------------------------------------------------------------------------------------------

static const float PL_PI = 3.14159265;

// Small integer hash -> [0, 1)
float PL_Hash(uint2 p, uint seed)
{
    uint h = p.x * 0x8da6b343u ^ p.y * 0xd8163841u ^ seed * 0xcb1ab31fu;
    h ^= h >> 13; h *= 0x5bd1e995u; h ^= h >> 15;
    return (h & 0x00ffffffu) / 16777216.0;
}

// Unit direction (sphere surface, object space) -> equirectangular UV in [0,1]^2
float2 PL_DirToUV(float3 d)
{
    float u = atan2(d.z, d.x) / (2.0 * PL_PI) + 0.5;
    float v = acos(clamp(d.y, -1.0, 1.0)) / PL_PI;
    return float2(u, v);
}

// Inverse of PL_DirToUV
float3 PL_UVToDir(float2 uv)
{
    float phi = (uv.x - 0.5) * 2.0 * PL_PI;
    float theta = uv.y * PL_PI;
    float s = sin(theta);
    return float3(s * cos(phi), cos(theta), s * sin(phi));
}

struct PL_Texel
{
    uint2  id;          // integer texel coordinate
    float3 centerDirOS; // object-space surface direction at the texel centre
    float3 tangentOS;   // along +u
    float3 bitangentOS; // along +v
};

PL_Texel PL_GetTexel(float3 localPos)
{
    const float2 res = float2(PL_TEXELS_U, PL_TEXELS_V);
    float2 uv = PL_DirToUV(normalize(localPos));
    float2 texel = min(floor(uv * res), res - 1.0);

    PL_Texel t;
    t.id = uint2(texel);
    float2 centerUV = (texel + 0.5) / res;
    t.centerDirOS = PL_UVToDir(centerUV);

    float phi = (centerUV.x - 0.5) * 2.0 * PL_PI;
    t.tangentOS = float3(-sin(phi), 0.0, cos(phi));
    t.bitangentOS = normalize(cross(t.centerDirOS, t.tangentOS));
    return t;
}

// Flat material: one colour and one roughness for the whole surface. All the per-texel
// variation comes from the faceted normals below, not from the texture.
void PL_SampleMaterial(uint2 id, float3 baseColor, out float3 albedo, out float roughness)
{
    albedo = baseColor;
    roughness = PL_ROUGHNESS;
}

// Snaps a surface position to the centre of a world-space texel grid, used to pixelate the shadows
// received by regular (non pixel-lit) surfaces. The grid is laid out on the two world axes most
// parallel to the surface, and the snapped point is slid back onto the surface plane along the
// remaining axis so the shadow lookup stays on the surface.
float3 PL_SnapToWorldTexel(float3 p, float3 n, float texelSize)
{
    texelSize = max(texelSize, 1e-4);
    float3 snapped = (floor(p / texelSize) + 0.5) * texelSize;
    float3 an = abs(n);

    if (an.x >= an.y && an.x >= an.z) {
        snapped.x = p.x - (n.y * (snapped.y - p.y) + n.z * (snapped.z - p.z)) / n.x;
    } else if (an.y >= an.z) {
        snapped.y = p.y - (n.x * (snapped.x - p.x) + n.z * (snapped.z - p.z)) / n.y;
    } else {
        snapped.z = p.z - (n.x * (snapped.x - p.x) + n.y * (snapped.y - p.y)) / n.z;
    }
    return snapped;
}

float PL_Quantize(float x, int bands)
{
    if (bands <= 0) return x;
    return floor(x * bands + 0.5) / bands;
}

// Returns the final linear colour for a per-texel lit sphere fragment.
//  localPos       : unscaled object-space vertex position (sphere centred at the origin)
//  normalRows     : rows of the object->world normal matrix
//  objectCenterWS : world-space centre of the sphere
//  positionWS     : interpolated world-space fragment position (only used for the radius)
//  sampleShadow   : callback-style shadow lookup is done by the caller with the returned position
float3 PL_ShadeTexel(
    float3 localPos,
    float3 normalRow0, float3 normalRow1, float3 normalRow2,
    float3 objectCenterWS,
    float3 positionWS,
    float3 baseColor,
    float3 cameraPos,
    float3 lightDirWS,          // direction the light travels (pointing away from the light)
    int lightBands,             // diffuse quantisation steps (0 = smooth)
    int specularBands,          // specular quantisation steps (0 = smooth)
    out float3 texelCenterWS,   // snapped position, use it for the shadow lookup
    out float3 texelNormalWS,
    out float3 litNoShadow,
    out float3 ambientTerm)
{
    PL_Texel t = PL_GetTexel(localPos);

    float3 albedo; float roughness;
    PL_SampleMaterial(t.id, baseColor, albedo, roughness);

    // Per-texel normal: each texel acts as its own little flat face, with a normal pointing
    // straight out of the sphere at the texel's centre.
    float3 nOS = t.centerDirOS;

    float3x3 normalMatrix = float3x3(normalRow0, normalRow1, normalRow2);
    float3 n = normalize(mul(normalMatrix, nOS));
    float3 centerN = normalize(mul(normalMatrix, t.centerDirOS));

    // Snap the shading position to the texel centre so view-dependent terms are flat too
    float radiusWS = length(positionWS - objectCenterWS);
    texelCenterWS = objectCenterWS + centerN * radiusWS;
    texelNormalWS = centerN;

    float3 L = normalize(-lightDirWS);
    float3 V = normalize(cameraPos - texelCenterWS);
    float3 H = normalize(L + V);

    float ndl = saturate(dot(n, L));
    float diffuse = PL_Quantize(ndl, lightBands);

    float specPower = lerp(256.0, 4.0, roughness);
    float specIntensity = (1.0 - roughness) * 1.4;
    float spec = pow(saturate(dot(n, H)), specPower) * specIntensity * step(0.0, ndl);
    spec = PL_Quantize(saturate(spec), specularBands);

    ambientTerm = albedo * PL_AMBIENT;
    litNoShadow = albedo * diffuse + spec.xxx;
    return ambientTerm + litNoShadow;
}

#endif // PIXEL_LIGHTING_HLSL
