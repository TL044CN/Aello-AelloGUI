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

/// @brief ImGui window displaying an AssetPreviewLayer's render target with
///        cube/sphere toggle and drag controls
/// @ingroup cpp_api
class PreviewWindow {
private:
    AssetPreviewLayer& mLayer;
    VkDescriptorSet mTextureId = VK_NULL_HANDLE; ///< Registered on first draw()
    bool mOpen = false;
    bool mDragging = false; ///< Left-button orbit drag in progress
    bool mPanning = false;  ///< Right-button pan drag in progress

public:
    /// @param layer The AssetPreviewLayer to display - must outlive this window
    explicit PreviewWindow(AssetPreviewLayer& layer) : mLayer(layer) {}

    /// @brief Show the window
    void open() {
        mOpen = true;
    }

    /// @brief Draw the window if open - call once per frame from onRender()
    void draw();
};

} // namespace Aello::GUI
