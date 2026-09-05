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

/// @brief ImGui window previewing every loaded IMaterialAsset/ITextureAsset/
///        ITextureAtlasAsset/IParticleEmitterAsset - a thumbnail sampling each
///        material's "diffuseTexture" binding (the convention every material in
///        this codebase uses), each raw texture, each atlas's whole packed
///        canvas, and each particle emitter's own texture
/// @details Every thumbnail across every section shares ONE packed
///          DebugPreviewAtlas (built once, at construction, same as before ImGui
///          - see DebugPreviewAtlas's own doc comment for why) registered with
///          ImGui as ONE ImTextureID, so ImGui::Image() draws sub-rects of it via
///          UVRect rather than needing one registered texture per row. The
///          ImGui registration itself is lazy (first draw() call, not the
///          constructor) since it needs ImGuiLayer's backend already
///          initialized, which hasn't happened yet at the point every debug
///          window is normally constructed (before the app's onAttach() loop).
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
    VkDescriptorSet mAtlasTextureId = VK_NULL_HANDLE; ///< Registered lazily - see this class's own doc comment
    std::vector<Row> mMaterialRows;
    std::vector<Row> mTextureRows;
    std::vector<Row> mAtlasRows;
    std::vector<Row> mParticleRows;
    bool mOpen = false;

    /// @brief Draw one section's label plus a scrollable row of thumbnails
    void drawSection(const char* title, const std::vector<Row>& rows, const glm::vec2& previewSize);

public:
    /// @brief Builds the shared preview atlas from every currently-loaded asset
    ///        and resolves every row's final UVRect - assets loaded after
    ///        construction won't appear (matches the pre-ImGui version's own
    ///        one-shot-at-startup behavior)
    /// @param resourceManager Polled for its loaded assets
    /// @param renderer Used to build the shared preview atlas, and passed to
    ///                 AssetPreviewLayer::previewX() when a row is clicked
    /// @param previewLayer Reconfigured by a row click - must outlive this window
    /// @param openPreview Called after a row click reconfigures previewLayer -
    ///                    typically PreviewWindow::open() on whichever
    ///                    PreviewWindow the caller owns
    MaterialDebugWindow(ResourceManager& resourceManager, IRenderer& renderer, AssetPreviewLayer& previewLayer,
                        std::function<void()> openPreview);

    /// @brief Show the window - called by DebugMenuLayer's own "Materials" button
    void open() {
        mOpen = true;
    }

    /// @brief Draw the window if open - call once per frame from an
    ///        ImGui-drawing layer's onRender(), before ImGuiLayer's own (see
    ///        ImGuiLayer's doc comment on frame ordering) and only once
    ///        ImGuiLayer::onAttach() has already run (see this class's own doc
    ///        comment on lazy texture registration)
    void draw();
};

} // namespace Aello::GUI
