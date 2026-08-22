/**
 * @file DebugMenuLayer.cpp
 * @author Shodan
 * @brief F2-toggled launcher for the debug inspector windows
 * @version 0.1
 * @date 2026-08-23
 *
 * @copyright Copyright (c) 2026
 *
 */
#include "Aello_GUI/Debug/DebugMenuLayer.hpp"

#include <Aello/Event/KeyboardEvent.hpp>

#include <imgui.h>

#include <GLFW/glfw3.h>

#include <cfloat>

namespace Aello::GUI {

DebugMenuLayer::DebugMenuLayer(ResourceManager& resourceManager, IRenderer& renderer, AssetPreviewLayer& previewLayer)
    : mPreviewWindow(previewLayer), mMaterialWindow(resourceManager, renderer, previewLayer, [this]() {
          mPreviewWindow.open();
      }) {}

void DebugMenuLayer::onAttach(IRenderer& /*renderer*/) {}

void DebugMenuLayer::onDetach() {}

void DebugMenuLayer::onRender(IRenderer& /*renderer*/) {
    if (mMenuOpen) {
        ImGui::SetNextWindowSize(ImVec2(160.0f, 0.0f), ImGuiCond_FirstUseEver);
        if (ImGui::Begin("Debug Menu", &mMenuOpen, ImGuiWindowFlags_NoResize)) {
            if (ImGui::Button("Log", ImVec2(-FLT_MIN, 0.0f))) mLogWindow.open();
            if (ImGui::Button("Sprites", ImVec2(-FLT_MIN, 0.0f))) mSpriteWindow.open();
            if (ImGui::Button("Materials", ImVec2(-FLT_MIN, 0.0f))) mMaterialWindow.open();
        }
        ImGui::End();
    }

    mLogWindow.draw();
    mSpriteWindow.draw();
    mMaterialWindow.draw();
    mPreviewWindow.draw();
}

void DebugMenuLayer::onUpdate(float /*deltaTime*/, IRenderer& /*renderer*/) {}

bool DebugMenuLayer::onKeyboard(const KeyboardEvent& event) {
    if (event.getKey() == GLFW_KEY_F2 && event.getAction() == GLFW_PRESS) {
        mMenuOpen = not mMenuOpen;
        return true;
    }
    return false;
}

} // namespace Aello::GUI
