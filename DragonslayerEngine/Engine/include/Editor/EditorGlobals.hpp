#pragma once

#include "Components/HierarchySelection.hpp"
#include "Core/Export.hpp"
#include "EditorCamera.hpp"

// The currently selected element in the hierarchy
extern ENGINE_API HierarchySelection gHierarchySelection;

// The editor camera
extern ENGINE_API EditorCamera* gEditorCamera;

// Whether we are playing the game or just editing
extern ENGINE_API bool gIsPlayingGame;

// Whether we are detached from game
extern ENGINE_API bool gDetachedFromGame;

// Name of the imgui's editor window the game is rendered into
inline constexpr const char* EDITOR_VIEWPORT_WINDOW_NAME = "Viewport";

// Screen-space rect (relative to the main window) of the image inside the editor viewport window
struct EditorViewport {
    float x = 0.f;
    float y = 0.f;
    float width = 0.f;
    float height = 0.f;
    bool isHovered = false;
    // Whether the cursor is over (or dragging) the transform gizmo drawn inside the viewport this frame
    bool isGizmoHovered = false;
    // Toggled from the Window menu or the window's close button
    bool isOpen = true;
};

// Updated at the start of every editor frame by the renderer
extern ENGINE_API EditorViewport gEditorViewport;
