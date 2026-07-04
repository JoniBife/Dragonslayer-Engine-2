#pragma once

#include <ECS/Component.hpp>

DSTRUCT(ShootV4Handle, .numComponents = 1, .hasMetadata = true, .isDisplayable = true) final {

    GENERATE_DSTRUCT_BODY(ShootV4Handle)

    float animationDuration = .3f;

#if WITH_EDITOR
    void OnHierarchy(Entity entity){
        ImGui::InputFloat("Animation Duration (s)", &animationDuration);
    }
#endif

}; END_DSTRUCT(ShootV4Handle)
