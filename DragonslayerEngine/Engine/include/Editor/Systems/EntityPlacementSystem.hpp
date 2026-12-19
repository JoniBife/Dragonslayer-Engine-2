#pragma once

#include "ECS/System.hpp"

class EntityPlacementSystem final {

    GENERATE_SYSTEM_BODY(EntityPlacementSystem)

public:
    void Update(ThreadContext& threadContext, Vault& vault);
};
