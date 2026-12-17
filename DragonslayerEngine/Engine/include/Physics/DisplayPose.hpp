#pragma once

#include "Core/EngineGlobals.hpp"
#include "Math/Quat.hpp"
#include "Math/Vec3.hpp"
#include "Physics/Components/CharacterController.hpp"
#include "Physics/Components/DynamicRigidBody.hpp"
#include "Runtime/Components/Transform.hpp"

// The location and rotation an entity is actually displayed at this frame.
struct DisplayPose {
    Vec3 location;
    Quat rotation;
};

// Computes where an entity is displayed. Physics runs at a fixed rate, so physics-driven entities are
// interpolated between their last and current physics update. Anything that must line up visually with
// the rendered entity (renderer, gizmos, debug draws...) should go through this function.
NO_DISCARD FORCE_INLINE DisplayPose ComputeDisplayPose(
    const Transform& transform,
    const DynamicRigidBody* body,
    const CharacterController* characterController,
    const bool interpolate = gInterpolateWithPhysics) {

    if (interpolate && body) {
        return {body->GetInterpolatedPosition(transform.location), body->GetInterpolatedRotation(transform.rotation)};
    }
    if (interpolate && characterController) {
        return {characterController->GetInterpolatedPosition(transform.location), characterController->GetInterpolatedRotation(transform.rotation)};
    }
    return {transform.location, transform.rotation};
}
