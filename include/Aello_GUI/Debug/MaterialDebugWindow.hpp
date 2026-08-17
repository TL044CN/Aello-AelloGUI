/**
 * @file MaterialDebugWindow.hpp
 * @author Shodan
 * @brief F2 debug menu window previewing every loaded material/texture/atlas
 * @version 0.1
 * @date 2026-08-17
 *
 * @copyright Copyright (c) 2026
 *
 */
#pragma once

#include "Aello_GUI/Containers/Window.hpp"
#include "Aello_GUI/Controls/Label.hpp"
#include "Aello_GUI/Core/PopupWindow.hpp"
#include "Aello_GUI/Debug/PreviewListView.hpp"

#include <Aello/Resource/IFontAsset.hpp>
#include <Aello/Resource/IMaterialAsset.hpp>
#include <Aello/Resource/ITextureAsset.hpp>
#include <Aello/Resource/ITextureAtlasAsset.hpp>
#include <Aello/Resource/ResourceManager.hpp>

#include <algorithm>
#include <cstdint>
#include <memory>
#include <string>
#include <vector>

namespace Aello::GUI {

/// @brief Popup window previewing every loaded IMaterialAsset/ITextureAsset/
///        ITextureAtlasAsset - a thumbnail sampling each material's
///        "diffuseTexture" binding (the convention every material in this
///        codebase uses), each raw texture, and each atlas's whole packed
///        canvas
/// @details Fixed, viewport-safe window size regardless of how many assets
///          are loaded - each section is its own scrollable PreviewListView
///          rather than the window growing to fit its content (which could
///          push the title bar/close button off-screen).
class MaterialDebugWindow : public PopupWindow {
private:
    static constexpr glm::vec2 kPreviewSize{40.0f, 40.0f};
    static constexpr glm::vec2 kAtlasPreviewSize{160.0f, 100.0f};
    static constexpr float kSectionLabelHeightPx = 22.0f;
    static constexpr float kMaterialsListHeightPx = 4.0f * (kPreviewSize.y + 8.0f);
    static constexpr float kTexturesListHeightPx = 3.0f * (kPreviewSize.y + 8.0f);
    static constexpr float kAtlasesListHeightPx = 2.0f * (kAtlasPreviewSize.y + 8.0f);
    static constexpr float kChromeAllowancePx = 44.0f; ///< Title bar + bottom padding
    static constexpr glm::vec2 kWindowSize{640.0f, kChromeAllowancePx + 3.0f * kSectionLabelHeightPx +
                                                       kMaterialsListHeightPx + kTexturesListHeightPx +
                                                       kAtlasesListHeightPx};

    /// @brief Resolve a material's "diffuseTexture" binding into a preview
    ///        entry - either a direct file path or an atlas region
    static PreviewListView::Entry materialEntry(const std::shared_ptr<IMaterialAsset>& material,
                                                ResourceManager& resourceManager) {
        PreviewListView::Entry entry;
        entry.caption = material->getPath().string();

        auto texturePaths = material->getTexturePaths();
        auto atlasRefs = material->getAtlasTextureRefs();
        if (auto it = texturePaths.find("diffuseTexture"); it != texturePaths.end()) {
            std::string path = it->second;
            entry.bindFn = [path, &resourceManager](IPipeline& pipeline) {
                return resourceManager.load<ITextureAsset>(path)->instantiate(pipeline, "dragTexture",
                                                                              ITexture::Filter::Nearest);
            };
        } else if (auto it = atlasRefs.find("diffuseTexture"); it != atlasRefs.end() && it->second.atlas.has_value()) {
            std::string atlasPath = *it->second.atlas;
            auto atlasAsset = resourceManager.load<ITextureAtlasAsset>(atlasPath);
            if (it->second.region) entry.uvRect = atlasAsset->getRegion(*it->second.region);
            entry.bindFn = [atlasPath, &resourceManager](IPipeline& pipeline) {
                return resourceManager.load<ITextureAtlasAsset>(atlasPath)->instantiate(pipeline, "dragTexture",
                                                                                        ITexture::Filter::Nearest);
            };
        }
        return entry;
    }

public:
    /// @param width The main window's width, in pixels
    /// @param height The main window's height, in pixels
    /// @param font Font for this window's own widgets - must outlive this window
    /// @param resourceManager Polled for its loaded assets - must outlive this window
    MaterialDebugWindow(uint32_t width, uint32_t height, std::shared_ptr<IFontAsset> font,
                        ResourceManager& resourceManager)
        : PopupWindow(width, height, font) {
        // Clamped to never go negative - if this window's fixed size somehow
        // exceeded the viewport (a very small app window), it would still
        // start on-screen with its title bar/close button reachable, rather
        // than centering into negative space above the visible area.
        glm::vec2 pos(std::max(0.0f, (static_cast<float>(width) - kWindowSize.x) * 0.5f),
                      std::max(0.0f, (static_cast<float>(height) - kWindowSize.y) * 0.5f));

        auto window = std::make_unique<Window>(mFont, "Materials");
        window->setRect(Rect{pos, kWindowSize});
        Window* windowPtr = window.get();
        window->setOnClose([windowPtr]() {
            windowPtr->setVisible(false);
        });

        Rect content = window->getContentRect();
        float cursorY = content.position.y;

        auto addSection = [&](const char* title, float listHeight, const glm::vec2& previewSize,
                              std::vector<PreviewListView::Entry> entries) {
            window->addChild(std::make_unique<Label>(mFont, title))
                ->setRect(
                    Rect{glm::vec2(content.position.x, cursorY), glm::vec2(content.size.x, kSectionLabelHeightPx)});
            cursorY += kSectionLabelHeightPx;

            Rect listRect{glm::vec2(content.position.x, cursorY), glm::vec2(content.size.x, listHeight)};
            window->addChild(std::make_unique<PreviewListView>(mFont, listRect, previewSize, std::move(entries)));
            cursorY += listHeight;
        };

        std::vector<PreviewListView::Entry> materialEntries;
        for (const auto& material : resourceManager.getLoaded<IMaterialAsset>())
            materialEntries.push_back(materialEntry(material, resourceManager));
        addSection("Materials", kMaterialsListHeightPx, kPreviewSize, std::move(materialEntries));

        std::vector<PreviewListView::Entry> textureEntries;
        for (const auto& texture : resourceManager.getLoaded<ITextureAsset>()) {
            PreviewListView::Entry entry;
            entry.caption = texture->getPath().string();
            entry.bindFn = [texture](IPipeline& pipeline) {
                return texture->instantiate(pipeline, "dragTexture", ITexture::Filter::Nearest);
            };
            textureEntries.push_back(std::move(entry));
        }
        addSection("Textures", kTexturesListHeightPx, kPreviewSize, std::move(textureEntries));

        std::vector<PreviewListView::Entry> atlasEntries;
        for (const auto& atlas : resourceManager.getLoaded<ITextureAtlasAsset>()) {
            PreviewListView::Entry entry;
            entry.caption = atlas->getPath().string();
            entry.bindFn = [atlas](IPipeline& pipeline) {
                return atlas->instantiate(pipeline, "dragTexture", ITexture::Filter::Nearest);
            };
            atlasEntries.push_back(std::move(entry));
        }
        addSection("Atlases", kAtlasesListHeightPx, kAtlasPreviewSize, std::move(atlasEntries));

        setRoot(std::move(window));
        mRoot->setVisible(false);
    }
};

} // namespace Aello::GUI
