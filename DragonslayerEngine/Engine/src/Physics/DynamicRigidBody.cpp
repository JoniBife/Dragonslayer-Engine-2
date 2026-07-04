#include "Physics/Components/DynamicRigidBody.hpp"

#include <extensions/PxRigidBodyExt.h>

#if WITH_EDITOR
#include <imgui.h>
#include "Editor/ImGuiExtensions.hpp"
#endif

using namespace physx;

void DynamicRigidBody::SetMass(float mass, bool updateInertia) {
    if (updateInertia) {
        PxRigidBodyExt::setMassAndUpdateInertia(*body, mass);
    } else {
        body->setMass(mass);
    }
}

#if WITH_EDITOR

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

        // TODO @Feature Physics Material!
    }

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

    ImGui::PopID();
}

static void CreateDefaultGeometry(
    const PxGeometryType::Enum& type,
    DynamicRigidBody& body,
    const Transform& transform) {

    switch (type) {
        case PxGeometryType::eSPHERE:
            body.AddExclusiveShape(PxSphereGeometry(transform.scale.x * .5f));
            break;
        case PxGeometryType::eBOX:
            body.AddExclusiveShape(PxBoxGeometry(
                transform.scale.x * .5f,
                transform.scale.y * .5f,
                transform.scale.z * .5f
            ));
            break;
        case PxGeometryType::eCAPSULE:
            body.AddExclusiveShape(PxCapsuleGeometry(
                transform.scale.x * .5f,
                transform.scale.y * .5f
            ));
            break;
        case PxGeometryType::ePLANE:
            body.AddExclusiveShape(PxPlaneGeometry());
            break;
        default:
            break;
    }
}

void DynamicRigidBody::OnHierarchy(Entity entity) {

    PxRigidDynamic& bodyRef = *this->body;

    ImGui::BeginDisabled();

    //Vec3 linearVelocity = ToDS(body.getLinearVelocity());
    //Vec3 angularVelocity = ToDS(body.getAngularVelocity());
    //ImGui::InputVec3("Linear Velocity", linearVelocity);
    //ImGui::InputVec3("Angular Velocity", angularVelocity);

    //bool isSleeping = body.isSleeping();
    //ImGui::Checkbox("Is Sleeping", &isSleeping);

    ImGui::Checkbox("Add To Scene Manually", &addManually);

    ImGui::EndDisabled();

    ImGui::PushItemWidth(100.f);
    float mass = bodyRef.getMass();
    if (ImGui::InputFloat("Mass", &mass, 0, 0, "%.10f")) {
        mass = mass <= 0.f ? .00001f : mass;
        PxRigidBodyExt::setMassAndUpdateInertia(bodyRef, mass);
    }

    uint32 unsignedPositionIterations;
    uint32 unsignedVelocityIterations;
    bodyRef.getSolverIterationCounts(unsignedPositionIterations, unsignedVelocityIterations);

    int positionIterations = unsignedPositionIterations;
    int velocityIterations = unsignedVelocityIterations;
    const bool modifiedPositionIterations = ImGui::InputInt("Min Position Iterations", &positionIterations);
    const bool modifiedVelocityIterations = ImGui::InputInt("Min Velocity Iterations", &velocityIterations);

    if (modifiedPositionIterations || modifiedVelocityIterations) {
        positionIterations = std::clamp(positionIterations, 1, 255);
        velocityIterations = std::clamp(velocityIterations, 1, 255);
        bodyRef.setSolverIterationCounts(positionIterations, velocityIterations);
    }
    ImGui::PopItemWidth();

    const PxRigidBodyFlags rigidBodyFlags = bodyRef.getRigidBodyFlags();
    bool isKinematic = rigidBodyFlags.isSet(PxRigidBodyFlag::eKINEMATIC);
    if (ImGui::Checkbox("Is Kinematic", &isKinematic)) {
        bodyRef.setRigidBodyFlag(PxRigidBodyFlag::eKINEMATIC, isKinematic);
    }

    const PxActorFlags actorFlags = bodyRef.getActorFlags();
    bool withGravity = !actorFlags.isSet(PxActorFlag::eDISABLE_GRAVITY);
    if (ImGui::Checkbox("With Gravity", &withGravity)) {
        bodyRef.setActorFlag(PxActorFlag::eDISABLE_GRAVITY, !withGravity);
    }

    const PxRigidDynamicLockFlags rigidDynamicLockFlags = bodyRef.getRigidDynamicLockFlags();
    bool lockLinearX = rigidDynamicLockFlags.isSet(PxRigidDynamicLockFlag::eLOCK_LINEAR_X);
    bool lockLinearY = rigidDynamicLockFlags.isSet(PxRigidDynamicLockFlag::eLOCK_LINEAR_Y);
    bool lockLinearZ = rigidDynamicLockFlags.isSet(PxRigidDynamicLockFlag::eLOCK_LINEAR_Z);
    bool lockAngularX = rigidDynamicLockFlags.isSet(PxRigidDynamicLockFlag::eLOCK_ANGULAR_X);
    bool lockAngularY = rigidDynamicLockFlags.isSet(PxRigidDynamicLockFlag::eLOCK_ANGULAR_Y);
    bool lockAngularZ = rigidDynamicLockFlags.isSet(PxRigidDynamicLockFlag::eLOCK_ANGULAR_Z);

    ImGui::Text("Constrain Translation");
    ImGui::PushID("Linear");

    ImGui::AlignTextToFramePadding();
    ImGui::TextColored(ImVec4(1, 0, 0, 1), "X");
    ImGui::SameLine();
    if (ImGui::Checkbox("##X", &lockLinearX)) {
        bodyRef.setRigidDynamicLockFlag(PxRigidDynamicLockFlag::eLOCK_LINEAR_X, lockLinearX);
    }

    ImGui::SameLine();
    ImGui::TextColored(ImVec4(0, 1, 0, 1), "Y");
    ImGui::SameLine();
    if (ImGui::Checkbox("##Y", &lockLinearY)) {
        bodyRef.setRigidDynamicLockFlag(PxRigidDynamicLockFlag::eLOCK_LINEAR_Y, lockLinearY);
    }

    ImGui::SameLine();
    ImGui::TextColored(ImVec4(0, 0, 1, 1), "Z");
    ImGui::SameLine();
    if (ImGui::Checkbox("##Z", &lockLinearZ)) {
        bodyRef.setRigidDynamicLockFlag(PxRigidDynamicLockFlag::eLOCK_LINEAR_Z, lockLinearZ);
    }

    ImGui::PopID();

    ImGui::Text("Constrain Rotation");
    ImGui::PushID("Angular");

    ImGui::AlignTextToFramePadding();
    ImGui::TextColored(ImVec4(1, 0, 0, 1), "X");
    ImGui::SameLine();
    if (ImGui::Checkbox("##X", &lockAngularX)) {
        bodyRef.setRigidDynamicLockFlag(PxRigidDynamicLockFlag::eLOCK_ANGULAR_X, lockAngularX);
    }

    ImGui::SameLine();
    ImGui::TextColored(ImVec4(0, 1, 0, 1), "Y");
    ImGui::SameLine();
    if (ImGui::Checkbox("##Y", &lockAngularY)) {
        bodyRef.setRigidDynamicLockFlag(PxRigidDynamicLockFlag::eLOCK_ANGULAR_Y, lockAngularY);
    }

    ImGui::SameLine();
    ImGui::TextColored(ImVec4(0, 0, 1, 1), "Z");
    ImGui::SameLine();
    if (ImGui::Checkbox("##Z", &lockAngularZ)) {
        bodyRef.setRigidDynamicLockFlag(PxRigidDynamicLockFlag::eLOCK_ANGULAR_Z, lockAngularZ);
    }

    ImGui::PopID();

    ImGui::SeparatorText("Shapes");

    static bool visualizeShapes = false;
    ImGui::Checkbox("Visualize Shapes", &visualizeShapes);

    const uint32 numShapes = bodyRef.getNbShapes();

    if (numShapes > 0) {
        TempArray<PxShape*> shapes(numShapes, nullptr);
        bodyRef.getShapes(shapes.GetData(), numShapes);
        for (PxShape* shape : shapes) {
            DisplayShape(*shape, *reinterpret_cast<PxRigidBody*>(body));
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

    constexpr GeometryTypeNamePair geometryTypes[] = {
        { PxGeometryType::eSPHERE, "Sphere" },
        { PxGeometryType::eBOX, "Box" },
        { PxGeometryType::eCAPSULE, "Capsule" },
        { PxGeometryType::ePLANE, "Plane" }
        // TODO @Feature Add remaining types
    };

    if (ImGui::BeginPopup(shapesPopupID)) {

        for (const GeometryTypeNamePair& pair : geometryTypes) {

            if (ImGui::Selectable(pair.name)) {
                CreateDefaultGeometry(pair.type, *this, gVault->GetComponent<Transform>(entity));
            }
        }

        ImGui::EndPopup();
    }

    ImGui::PopStyleVar();
}
#endif
