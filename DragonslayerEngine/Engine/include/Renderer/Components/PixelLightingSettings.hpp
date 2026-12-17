#pragma once

#include "ECS/Component.hpp"

// Scene-wide settings for the per-texel ("pixel art") lighting experiment, see PixelLighting.hlsl.
// Only one can exist per scene; the renderer reads it every frame. Without one, the defaults below are used.
DSTRUCT(PixelLightingSettings, .numComponents = 1, .isSerializable = true, .hasMetadata = true, .isDisplayable = true) final {

    GENERATE_DSTRUCT_BODY(PixelLightingSettings)

    static constexpr int32 MAX_BANDS = 32;

    int32 lightBands = 4;    // Diffuse quantisation steps, 0 = smooth
    int32 specularBands = 3; // Specular quantisation steps, 0 = smooth

#if WITH_EDITOR
    void OnHierarchy(Entity entity) {
        ImGui::SliderInt("Light Bands", &lightBands, 0, MAX_BANDS);
        ImGui::SetItemTooltip("Diffuse light steps, 0 = smooth");
        ImGui::SliderInt("Specular Bands", &specularBands, 0, MAX_BANDS);
        ImGui::SetItemTooltip("Specular highlight steps, 0 = smooth");
    }
#endif

}; END_DSTRUCT(PixelLightingSettings)
