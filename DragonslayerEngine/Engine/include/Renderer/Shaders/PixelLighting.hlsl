// Per-texel ("pixel art") lighting experiment.
//
// Idea: instead of lighting every screen pixel with a smoothly interpolated normal, every
// lighting input (normal, position, view vector, shadow lookup) is snapped to the centre of
// the texel it falls in. Every texel therefore gets exactly one flat shade, which gives the
// crunchy, hand-painted look of low-res textured 3D models while still reacting to real lights.
//
// For now this only targets the built-in sphere primitive, whose surface can be parameterised
// analytically (equirectangular UVs), so no mesh UVs or texture bindings are required yet.
// The "texture" (albedo, normal bumps, roughness) is generated procedurally per texel.

#ifndef PIXEL_LIGHTING_HLSL
#define PIXEL_LIGHTING_HLSL

// ---- Tweakables -------------------------------------------------------------------------------
#define PL_TEXELS_U        64      // texels around the equator
#define PL_TEXELS_V        32      // texels from pole to pole
#define PL_LIGHT_BANDS     4       // diffuse quantisation steps (0 = no quantisation)
#define PL_SPEC_BANDS      3       // specular quantisation steps (0 = no quantisation)
#define PL_BUMP_STRENGTH   0.35    // how far each texel's normal can tilt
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

// Procedural "pixel texture": a slightly mottled plate pattern with horizontal lames,
// darker seams, a highlight row under each seam, and per-texel bumps + roughness.
void PL_SampleMaterial(uint2 id, float3 baseColor, out float3 albedo, out float2 bump, out float roughness)
{
    float n = PL_Hash(id, 1u);
    uint row = id.y % 4u;

    float tone = lerp(0.82, 1.08, n);
    if (row == 0u)      tone *= 0.45;   // seam between plates
    else if (row == 1u) tone *= 1.18;   // lit lip just below the seam
    albedo = saturate(baseColor * tone);

    bump = float2(PL_Hash(id, 2u), PL_Hash(id, 3u)) * 2.0 - 1.0;
    if (row == 0u) bump.y -= 0.8;       // seams tilt away so they catch less light
    if (row == 1u) bump.y += 0.6;       // lips tilt up so they catch more

    roughness = lerp(0.25, 0.95, PL_Hash(id, 4u));
    if (row == 0u) roughness = 1.0;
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
    out float3 texelCenterWS,   // snapped position, use it for the shadow lookup
    out float3 texelNormalWS,
    out float3 litNoShadow,
    out float3 ambientTerm)
{
    PL_Texel t = PL_GetTexel(localPos);

    float3 albedo; float2 bump; float roughness;
    PL_SampleMaterial(t.id, baseColor, albedo, bump, roughness);

    // Per-texel normal: texel-centre normal tilted by the texel's bump value
    float3 nOS = normalize(t.centerDirOS + (t.tangentOS * bump.x + t.bitangentOS * bump.y) * PL_BUMP_STRENGTH);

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
    float diffuse = PL_Quantize(ndl, PL_LIGHT_BANDS);

    float specPower = lerp(256.0, 4.0, roughness);
    float specIntensity = (1.0 - roughness) * 1.4;
    float spec = pow(saturate(dot(n, H)), specPower) * specIntensity * step(0.0, ndl);
    spec = PL_Quantize(saturate(spec), PL_SPEC_BANDS);

    ambientTerm = albedo * PL_AMBIENT;
    litNoShadow = albedo * diffuse + spec.xxx;
    return ambientTerm + litNoShadow;
}

#endif // PIXEL_LIGHTING_HLSL
