/**
 * @file PreviewWindow.hpp
 * @author Shodan
 * @brief ImGui window hosting an AssetPreviewLayer's live viewport
 * @version 0.1
 * @date 2026-08-23
 *
 * @copyright Copyright (c) 2026
 *
 */
#pragma once

#include <vulkan/vulkan.h>

#include <glm/glm.hpp>

namespace Aello::GUI {

class AssetPreviewLayer;

/// @brief ImGui window displaying AssetPreviewLayer::getRenderTarget()'s live
///        texture, plus a Cube/Sphere toggle - the ImGui equivalent of the
///        old AssetPreviewWindow/AssetPreviewViewportWidget pair
/// @details The render target's texture is registered with ImGui's Vulkan
///          backend lazily (first draw() call, not the constructor - same
///          reasoning as MaterialDebugWindow's own lazy registration) and
///          only once: the same VkImageView is reused every frame (the
///          layer re-renders into it in place), so re-registering per frame
///          isn't needed - ImGui::Image() always shows this frame's content.
/// @details Reimplements AssetPreviewViewportWidget's exact drag semantics
///          (left-drag orbits in Object3D mode, right-drag pans in every
///          mode, scroll-while-hovered zooms) against ImGui's per-frame mouse
///          state instead of Aello's own cursor/button events - see this
///          class's own draw().
/// @ingroup cpp_api
class PreviewWindow {
private:
    AssetPreviewLayer& mLayer;
    VkDescriptorSet mTextureId = VK_NULL_HANDLE; ///< Registered lazily - see this class's own doc comment
    bool mOpen = false;
    bool mDragging = false; ///< Left-button orbit drag in progress
    bool mPanning = false;  ///< Right-button pan drag in progress

public:
    /// @param layer The layer this window displays/drives - must outlive this window
    explicit PreviewWindow(AssetPreviewLayer& layer) : mLayer(layer) {}

    /// @brief Show the window - called after a MaterialDebugWindow row click
    ///        reconfigures the layer (previewMaterial()/previewTexture()/
    ///        previewParticleEmitter())
    void open() {
        mOpen = true;
    }

    /// @brief Draw the window if open - call once per frame from an
    ///        ImGui-drawing layer's onRender(), before ImGuiLayer's own (see
    ///        ImGuiLayer's doc comment on frame ordering)
    void draw();
};

} // namespace Aello::GUI
