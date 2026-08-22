/**
 * @file PreviewWindow.cpp
 * @author Shodan
 * @brief ImGui window hosting an AssetPreviewLayer's live viewport
 * @version 0.1
 * @date 2026-08-23
 *
 * @copyright Copyright (c) 2026
 *
 */
#include "Aello_GUI/Debug/PreviewWindow.hpp"

#include "Aello_GUI/Debug/AssetPreviewLayer.hpp"

#include <Aello/Camera/ICamera.hpp>
#include <Aello/Platform/Vulkan/VulkanTexture.hpp>

#include <imgui.h>

#include <backends/imgui_impl_vulkan.h>

#include <GLFW/glfw3.h>

namespace Aello::GUI {

void PreviewWindow::draw() {
    if (not mOpen) {
        if (mDragging) {
            mLayer.getOrbitController().onMouseButton(GLFW_MOUSE_BUTTON_LEFT, GLFW_RELEASE);
            mDragging = false;
        }
        mPanning = false;
        return;
    }

    auto& texture = dynamic_cast<VulkanTexture&>(mLayer.getRenderTarget()->getTexture());
    if (mTextureId == VK_NULL_HANDLE) {
        mTextureId = ImGui_ImplVulkan_AddTexture(texture.getSampler(), texture.getImageView(),
                                                 VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL);
    }

    ImGui::SetNextWindowSize(ImVec2(380.0f, 360.0f), ImGuiCond_FirstUseEver);
    if (ImGui::Begin("Preview", &mOpen)) {
        if (mLayer.getMode() == AssetPreviewMode::Object3D) {
            if (ImGui::Button("Cube")) mLayer.setPrimitive(AssetPreviewPrimitive::Cube);
            ImGui::SameLine();
            if (ImGui::Button("Sphere")) mLayer.setPrimitive(AssetPreviewPrimitive::Sphere);
        }

        ImVec2 imageSize(static_cast<float>(texture.getWidth()), static_cast<float>(texture.getHeight()));
        ImVec2 imagePos = ImGui::GetCursorScreenPos();
        ImGui::Image(reinterpret_cast<ImTextureID>(mTextureId), imageSize);

        ImGui::SetCursorScreenPos(imagePos);
        ImGui::InvisibleButton("##PreviewViewport", imageSize);
        bool hovered = ImGui::IsItemHovered();
        ImGuiIO& io = ImGui::GetIO();
        auto& orbit = mLayer.getOrbitController();

        if (hovered && ImGui::IsMouseClicked(ImGuiMouseButton_Left) && mLayer.getMode() == AssetPreviewMode::Object3D) {
            mDragging = true;
            orbit.onMouseButton(GLFW_MOUSE_BUTTON_LEFT, GLFW_PRESS);
        }
        if (mDragging && ImGui::IsMouseReleased(ImGuiMouseButton_Left)) {
            mDragging = false;
            orbit.onMouseButton(GLFW_MOUSE_BUTTON_LEFT, GLFW_RELEASE);
        }
        if (mDragging) orbit.onMouseMove(io.MouseDelta.x, io.MouseDelta.y);

        if (hovered && ImGui::IsMouseClicked(ImGuiMouseButton_Right)) mPanning = true;
        if (mPanning && ImGui::IsMouseReleased(ImGuiMouseButton_Right)) mPanning = false;
        if (mPanning && (io.MouseDelta.x != 0.0f || io.MouseDelta.y != 0.0f)) {
            if (ICamera* camera = mLayer.getCamera()) {
                constexpr float kPanSpeed = 0.003f;
                float scale = kPanSpeed * orbit.getDistance();
                glm::vec3 pan =
                    -camera->getRight() * (io.MouseDelta.x * scale) + camera->getUp() * (io.MouseDelta.y * scale);
                orbit.setTarget(orbit.getTarget() + pan);
            }
        }

        if (hovered && io.MouseWheel != 0.0f) orbit.onMouseScroll(io.MouseWheel);
    } else {
        if (not mOpen) mLayer.setActive(false);
    }
    ImGui::End();
}

} // namespace Aello::GUI
