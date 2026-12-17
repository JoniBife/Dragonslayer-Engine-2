#pragma once

#include "Core/Export.hpp"
#include "Core/Types.hpp"

// The engine!
extern ENGINE_API class Engine* gEngine;

// Global time, gets updated by the time system
extern ENGINE_API struct Time gTime;

// Whether physics-driven entities are displayed interpolated between the last two physics updates.
extern ENGINE_API bool gInterpolateWithPhysics;

// The main allocator from where all the memory comes from
extern ENGINE_API class FreeListAllocator* gGlobalAllocator;

// The allocator dedicated to the active game
extern ENGINE_API FreeListAllocator* gGameAllocator;

// Using accessors because thread_local is not compatible with dllexport

// Per-thread temp allocator, this allocator gets cleared every frame
ENGINE_API class StackAllocator& GetThreadTempAllocator();

// The context of the current thread
ENGINE_API struct ThreadContext& GetThreadContext();
ENGINE_API void SetThreadContext(struct ThreadContext* context);
ENGINE_API bool HasThreadContext();

// Total of threads explicitly created by the engine
extern ENGINE_API uint32 gNumThreads;

// Global window
extern ENGINE_API class Window* gWindow;

// Main camera, if set to null will default to default camera defined in the renderer
extern ENGINE_API class Camera* gCamera;

// Currently used vault, if playing game represents the activeVault, else the editorVault
// TODO @Review Mixing both vaults might be confusing, perhaps they should be clearly separated
extern ENGINE_API class Vault* gVault;

namespace physx {
    class PxPhysics;
    class PxMaterial;
    class PxScene;
    class PxControllerManager;
}
extern ENGINE_API physx::PxPhysics* gPhysics;

extern ENGINE_API physx::PxMaterial* gDefaultPhysicsMaterial;

extern ENGINE_API physx::PxScene* gPhysicsScene;

extern ENGINE_API physx::PxControllerManager* gPhysicsControllerManager;
