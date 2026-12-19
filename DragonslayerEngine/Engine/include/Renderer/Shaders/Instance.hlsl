
// Must mirror C++ `Instance` in RendererCore.hpp
struct Instance
{
    row_major float4x4 modelMatrix;
    row_major float4x4 normalMatrix;
    float4 color;
    uint meshID;
    uint materialID;
    uint shaderID;
    uint flags;
    uint entityID;
    uint padding[3];
};