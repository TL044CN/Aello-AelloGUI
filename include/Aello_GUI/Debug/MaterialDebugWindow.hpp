/**
 * @file MaterialDebugWindow.hpp
 * @author Shodan
 * @brief F2 debug menu window previewing every loaded material/texture/atlas
 * @version 0.1
 * @date 2026-08-23
 *
 * @copyright Copyright (c) 2026
 *
 */
#pragma once

#include "Aello_GUI/Debug/DebugPreviewAtlas.hpp"

#include <Aello/Renderer/UVRect.hpp>
#include <Aello/Resource/Resource_fwd.hpp>

#include <vulkan/vulkan.h>

#include <functional>
#include <glm/glm.hpp>
#include <string>
#include <vector>

namespace Aello {

class IRenderer;

} // namespace Aello

namespace Aello::GUI {

class AssetPreviewLayer;

/// @brief ImGui window previewing every loaded material, texture, atlas, and
///        particle emitter as thumbnails
/// @details Thumbnails share one packed atlas. Texture registration is deferred
///          until draw().
/// @ingroup cpp_api
class MaterialDebugWindow {
private:
    static constexpr glm::vec2 kPreviewSize{40.0f, 40.0f};
    static constexpr glm::vec2 kAtlasPreviewSize{160.0f, 100.0f};

    /// @brief One already-packed row, ready to draw
    struct Row {
        std::string caption;
        UVRect uv;
        glm::vec2 renderSize;
        std::function<void()> onClick;
    };

    DebugPreviewAtlasHandle mAtlasHandle;
    VkDescriptorSet mAtlasTextureId = VK_NULL_HANDLE; ///< Registered on first draw()
    std::vector<Row> mMaterialRows;
    std::vector<Row> mTextureRows;
    std::vector<Row> mAtlasRows;
    std::vector<Row> mParticleRows;
    bool mOpen = false;

    /// @brief Draw one section's label plus a scrollable row of thumbnails
    void drawSection(const char* title, const std::vector<Row>& rows, const glm::vec2& previewSize);

public:
    /// @brief Construct a MaterialDebugWindow - builds the preview atlas at
    ///        construction
    /// @param resourceManager Must outlive this window
    /// @param renderer Must outlive this window
    /// @param previewLayer Must outlive this window
    /// @param openPreview Callback to open the preview window when a row is
    ///                    clicked
    MaterialDebugWindow(ResourceManager& resourceManager, IRenderer& renderer, AssetPreviewLayer& previewLayer,
                        std::function<void()> openPreview);

    /// @brief Show the window
    void open() {
        mOpen = true;
    }

    /// @brief Draw the window if open - call once per frame from onRender()
    void draw();
};

} // namespace Aello::GUI
