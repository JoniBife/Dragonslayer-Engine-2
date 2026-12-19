#include "Editor/Systems/EntityPlacementSystem.hpp"

#include "Runtime/Input.hpp"

void EntityPlacementSystem::Update(ThreadContext &threadContext, Vault &vault) {

    if (!threadContext.IsMainThread()) {
        return;
    }

    static NameString entityName = "";
    const char* createEntityPopupID = "createEntity";
    if (Input::IsKeyDown(KeyCode::LShift) && Input::IsKeyPressed(KeyCode::A)) {
        ImGui::OpenPopup(createEntityPopupID);
        entityName = "";
    }

    if (ImGui::BeginPopup(createEntityPopupID, ImGuiWindowFlags_None)) {

        ImGui::Text("Create Entity");

        // Ensures name input field is immediately on focus
        if (ImGui::IsWindowAppearing()) {
            ImGui::SetKeyboardFocusHere(0);
        }

        ImGui::SetNextItemWidth(-FLT_MIN);
        ImGui::SetNextItemShortcut(ImGuiMod_Ctrl | ImGuiKey_F, ImGuiInputFlags_Tooltip);
        ImGui::PushItemFlag(ImGuiItemFlags_NoNavDefaultFocus, true);
        ImGui::InputTextWithHint("##EntityName", "EntityName", entityName.Data(), entityName.Capacity(), ImGuiInputTextFlags_EscapeClearsAll);
        ImGui::PopItemFlag();
        if (ImGui::IsKeyPressed(ImGuiKey_Enter)) {
            vault.CreateEntity(entityName);
            ImGui::CloseCurrentPopup();
        }

        ImGui::EndPopup();
    }
}
