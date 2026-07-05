#pragma once

#include <imgui.h>

#include "Editor/ImGuiExtensions.hpp"

struct StaticRigidBody;
struct DynamicRigidBody;

static void DisplayShape(PxShape& shape, PxRigidBody& body) {

    ImGui::PushID(&shape);

    const PxGeometry& geometry = shape.getGeometry();

    bool isHeaderOpen = false;

    switch (geometry.getType()) {
        case PxGeometryType::eSPHERE:
            isHeaderOpen = ImGui::CollapsingHeader("Sphere", ImGuiTreeNodeFlags_Framed | ImGuiTreeNodeFlags_AllowOverlap);
            break;
        case PxGeometryType::eBOX:
            isHeaderOpen = ImGui::CollapsingHeader("Box", ImGuiTreeNodeFlags_Framed | ImGuiTreeNodeFlags_AllowOverlap);
            break;
        case PxGeometryType::eCAPSULE:
            isHeaderOpen = ImGui::CollapsingHeader("Capsule", ImGuiTreeNodeFlags_Framed | ImGuiTreeNodeFlags_AllowOverlap);
            break;
        case PxGeometryType::ePLANE:
            isHeaderOpen = ImGui::CollapsingHeader("Plane", ImGuiTreeNodeFlags_Framed | ImGuiTreeNodeFlags_AllowOverlap);
            break;
        default:
            isHeaderOpen = ImGui::CollapsingHeader("Unknown Shape", ImGuiTreeNodeFlags_Framed | ImGuiTreeNodeFlags_AllowOverlap);
            break;
    }

    ImGui::SameLine();
    const float buttonWidth = 30.0f;
    const float posX = ImGui::GetCursorPosX() + ImGui::GetContentRegionAvail().x - buttonWidth;
    ImGui::SetCursorPosX(posX);
    if (ImGui::Button("X", ImVec2(buttonWidth, 0))) {
        body.detachShape(shape);
        ImGui::PopID();
        return;
    }

    if (isHeaderOpen) {
        switch (geometry.getType()) {
            case PxGeometryType::eSPHERE: {
                PxSphereGeometry sphere = static_cast<const PxSphereGeometry&>(geometry);
                if (ImGui::InputFloat("Radius", &sphere.radius)) {
                    shape.setGeometry(sphere);
                }
                break;
            }
            case PxGeometryType::eBOX: {
                PxBoxGeometry box = static_cast<const PxBoxGeometry&>(geometry);
                if (ImGui::InputVec3("HalfExtents", ToDS(box.halfExtents))) {
                    shape.setGeometry(box);
                }
                break;
            }
            case PxGeometryType::eCAPSULE: {
                PxCapsuleGeometry capsule = static_cast<const PxCapsuleGeometry&>(geometry);
                const bool updatedRadius = ImGui::InputFloat("Radius", &capsule.radius);
                const bool updatedHalfHeight = ImGui::InputFloat("HalfHeight", &capsule.halfHeight);
                if (updatedRadius || updatedHalfHeight) {
                    shape.setGeometry(capsule);
                }
                break;
            }
            default:
                break;
        }

        PxTransform localPose = shape.getLocalPose();
        const bool updatedPosition = ImGui::InputVec3("Location", ToDS(localPose.p));
        const bool updatedRotation = ImGui::InputQuat("Rotation", ToDS(localPose.q));
        if (updatedPosition || updatedRotation) {
            shape.setLocalPose(localPose);
        }

        // TODO @Feature Physics Material and rest of options

        /*const PxFilterData simData = shape.getSimulationFilterData();
        file.Write(simData.word0);
        file.Write(simData.word1);
        file.Write(simData.word2);
        file.Write(simData.word3);

        const PxFilterData queryData = shape.getQueryFilterData();
        file.Write(queryData.word0);
        file.Write(queryData.word1);
        file.Write(queryData.word2);
        file.Write(queryData.word3);

        const uint16 rawFlags = static_cast<uint16>(static_cast<PxU32>(shape.getFlags()));
        file.Write(rawFlags);*/
    }

    ImGui::PopID();
}

template<typename PhysicsComponentType>
static void CreateDefaultGeometry(
    const PxGeometryType::Enum& type,
    PhysicsComponentType& bodyComponent,
    const Transform& transform) {

    switch (type) {
        case PxGeometryType::eSPHERE:
            bodyComponent.AddExclusiveShape(PxSphereGeometry(transform.scale.x * .5f));
            break;
        case PxGeometryType::eBOX:
            bodyComponent.AddExclusiveShape(PxBoxGeometry(
                transform.scale.x * .5f,
                transform.scale.y * .5f,
                transform.scale.z * .5f
            ));
            break;
        case PxGeometryType::eCAPSULE:
            bodyComponent.AddExclusiveShape(PxCapsuleGeometry(
                transform.scale.x * .5f,
                transform.scale.y * .5f
            ));
            break;
        case PxGeometryType::ePLANE:
            bodyComponent.AddExclusiveShape(PxPlaneGeometry());
            break;
        default:
            break;
    }
}

template<typename PhysicsComponentType>
static void DisplayPhysicsBodyShapes(PhysicsComponentType& bodyComponent, Entity entity) {

    static_assert(std::is_same_v<PhysicsComponentType, DynamicRigidBody> ||
        std::is_same_v<PhysicsComponentType, StaticRigidBody>,
        "bodyComponent only accepts DynamicRigidBody or StaticRigidBody");

    PxRigidBody& body = *reinterpret_cast<PxRigidBody*>(bodyComponent.body);

    ImGui::SeparatorText("Shapes");

    static bool visualizeShapes = false;
    ImGui::Checkbox("Visualize Shapes", &visualizeShapes);

    const uint32 numShapes = body.getNbShapes();

    if (numShapes > 0) {
        TempArray<PxShape*> shapes(numShapes, nullptr);
        body.getShapes(shapes.GetData(), numShapes);
        for (PxShape* shape : shapes) {
            DisplayShape(*shape, body);
            if (visualizeShapes) {
                // TODO @Feature Push wireframe debug visualization
            }
        }
    }

    ImGui::PushStyleVar(ImGuiStyleVar_ButtonTextAlign, ImVec2(0.5f, 0.5f));

    const char* shapesPopupID = "shapesPopup";
    // Button uses all available horizontal space
    if (ImGui::Button("Add Shape", ImVec2(-FLT_MIN, 0.0f))) {
        ImGui::OpenPopup(shapesPopupID);
    }

    struct GeometryTypeNamePair {
        PxGeometryType::Enum type;
        const char* name;
    };

    constexpr GeometryTypeNamePair staticGeometryTypes[] = {
        { PxGeometryType::eSPHERE, "Sphere" },
        { PxGeometryType::eBOX, "Box" },
        { PxGeometryType::eCAPSULE, "Capsule" },
        { PxGeometryType::ePLANE, "Plane" }
        // TODO @Feature add remaining types
    };

    constexpr GeometryTypeNamePair dynamicGeometryTypes[] = {
        { PxGeometryType::eSPHERE, "Sphere" },
        { PxGeometryType::eBOX, "Box" },
        { PxGeometryType::eCAPSULE, "Capsule" }
        // TODO @Feature add remaining types
    };

    if (ImGui::BeginPopup(shapesPopupID)) {

        if constexpr (std::is_same_v<PhysicsComponentType, StaticRigidBody>) {
            for (const GeometryTypeNamePair& pair : staticGeometryTypes) {
                if (ImGui::Selectable(pair.name)) {
                    CreateDefaultGeometry(pair.type, bodyComponent, gVault->GetComponent<Transform>(entity));
                }
            }
        } else {
            for (const GeometryTypeNamePair& pair : dynamicGeometryTypes) {
                if (ImGui::Selectable(pair.name)) {
                    CreateDefaultGeometry(pair.type, bodyComponent, gVault->GetComponent<Transform>(entity));
                }
            }
        }

        ImGui::EndPopup();
    }

    ImGui::PopStyleVar();
}
