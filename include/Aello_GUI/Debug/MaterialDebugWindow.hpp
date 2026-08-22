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
#include "Aello_GUI/Debug/AssetPreviewLayer.hpp"
#include "Aello_GUI/Debug/DebugPreviewAtlas.hpp"
#include "Aello_GUI/Debug/PreviewListView.hpp"

#include <Aello/Renderer/IRenderer.hpp>
#include <Aello/Resource/IFontAsset.hpp>
#include <Aello/Resource/IMaterialAsset.hpp>
#include <Aello/Resource/IParticleEmitterAsset.hpp>
#include <Aello/Resource/ITextureAsset.hpp>
#include <Aello/Resource/ITextureAtlasAsset.hpp>
#include <Aello/Resource/ResourceManager.hpp>

#include <algorithm>
#include <cstdint>
#include <memory>
#include <string>
#include <utility>
#include <vector>

namespace Aello::GUI {

/// @brief Popup window previewing every loaded IMaterialAsset/ITextureAsset/
///        ITextureAtlasAsset/IParticleEmitterAsset - a thumbnail sampling each
///        material's "diffuseTexture" binding (the convention every material in
///        this codebase uses), each raw texture, each atlas's whole packed
///        canvas, and each particle emitter's own texture
/// @details Fixed, viewport-safe window size regardless of how many assets are
///          loaded - each section is its own scrollable PreviewListView rather
///          than the window growing to fit its content. Every row across every
///          section shares ONE packed DebugPreviewAtlas (built once, here, at
///          construction) rather than one dedicated pipeline+texture per row.
class MaterialDebugWindow : public PopupWindow {
private:
    static constexpr glm::vec2 kPreviewSize{40.0f, 40.0f};
    static constexpr glm::vec2 kAtlasPreviewSize{160.0f, 100.0f};
    static constexpr float kSectionLabelHeightPx = 22.0f;
    static constexpr float kMaterialsListHeightPx = 4.0f * (kPreviewSize.y + 8.0f);
    static constexpr float kTexturesListHeightPx = 3.0f * (kPreviewSize.y + 8.0f);
    static constexpr float kAtlasesListHeightPx = 2.0f * (kAtlasPreviewSize.y + 8.0f);
    static constexpr float kParticlesListHeightPx = 2.0f * (kPreviewSize.y + 8.0f);
    static constexpr float kChromeAllowancePx = 44.0f; ///< Title bar + bottom padding
    static constexpr glm::vec2 kWindowSize{640.0f, kChromeAllowancePx + 4.0f * kSectionLabelHeightPx +
                                                       kMaterialsListHeightPx + kTexturesListHeightPx +
                                                       kAtlasesListHeightPx + kParticlesListHeightPx};

    /// @brief One row's data, minus its final UVRect - not resolvable until the whole
    ///        DebugPreviewAtlas has been packed (see this class's constructor)
    struct PendingRow {
        std::string atlasKey; ///< Empty if this row has nothing to preview (no atlasKey was
                              ///< registered) - resolves to UVRect::identity()
        std::string caption;
        std::function<void()> onClick;
        /// @brief This row's source-aspect-correct display size, from fitToBox() -
        ///        zero (default, for a row with no atlasKey) falls back to the
        ///        preview box in PreviewListView::Entry::renderSize's own default
        glm::vec2 renderSize = glm::vec2(0.0f);
    };

    /// @brief Largest size that fits within `box` while preserving `pixelWidth`/
    ///        `pixelHeight`'s own aspect ratio - used both as addSource()'s
    ///        downscale target (so packed pixels aren't pre-distorted) and as the
    ///        row's actual PreviewListView::Entry::renderSize
    static glm::vec2 fitToBox(uint32_t pixelWidth, uint32_t pixelHeight, const glm::vec2& box) {
        if (pixelWidth == 0 || pixelHeight == 0) return box;
        float scale = std::min(box.x / static_cast<float>(pixelWidth), box.y / static_cast<float>(pixelHeight));
        return glm::vec2(static_cast<float>(pixelWidth), static_cast<float>(pixelHeight)) * scale;
    }

    /// @brief Resolve a material's "diffuseTexture" binding into a packable texture plus a
    ///        dedup key - either the direct file it names, or a cropped copy of the atlas
    ///        region it references (see ITextureAtlasAsset::extractRegion())
    /// @return {key, texture} - texture is null (and key empty) if the material declares no
    ///         diffuseTexture binding
    static std::pair<std::string, std::shared_ptr<ITextureAsset>>
    resolveMaterialTexture(const std::shared_ptr<IMaterialAsset>& material, ResourceManager& resourceManager) {
        auto texturePaths = material->getTexturePaths();
        auto atlasRefs = material->getAtlasTextureRefs();
        if (auto it = texturePaths.find("diffuseTexture"); it != texturePaths.end()) {
            return {it->second, resourceManager.load<ITextureAsset>(it->second)};
        }
        if (auto it = atlasRefs.find("diffuseTexture"); it != atlasRefs.end() && it->second.atlas.has_value()) {
            std::string atlasPath = *it->second.atlas;
            auto atlasAsset = resourceManager.load<ITextureAtlasAsset>(atlasPath);
            if (it->second.region) {
                std::string key = atlasPath + "#region:" + *it->second.region;
                return {key, atlasAsset->extractRegion(*it->second.region)};
            }
        }
        return {std::string(), nullptr};
    }

public:
    /// @brief Constructs the material/texture/atlas debug window with viewport size and
    ///        resource references
    /// @param width The main window's width, in pixels
    /// @param height The main window's height, in pixels
    /// @param font Font for this window's own widgets - must outlive this window
    /// @param resourceManager Polled for its loaded assets - must outlive this window
    /// @param renderer Used to build the shared preview atlas, and passed to
    ///                 AssetPreviewLayer::previewX() when a row is clicked - must outlive
    ///                 this window
    /// @param previewLayer Reconfigured by a row click - must outlive this window
    /// @param previewPanel AssetPreviewWindow::getRoot() - shown after a row click
    ///                     reconfigures previewLayer. Pass the raw IWidget*, not
    ///                     the AssetPreviewWindow wrapper - the wrapper is
    ///                     typically a short-lived stack variable, but the
    ///                     widget getRoot() returns is owned by its GUILayer,
    ///                     which outlives it - must outlive this window
    MaterialDebugWindow(uint32_t width, uint32_t height, std::shared_ptr<IFontAsset> font,
                        ResourceManager& resourceManager, IRenderer& renderer, AssetPreviewLayer& previewLayer,
                        IWidget* previewPanel)
        : PopupWindow(width, height, font) {
        // Clamped to never go negative, so this window still starts on-screen
        // even if its fixed size exceeds a very small viewport.
        glm::vec2 pos(std::max(0.0f, (static_cast<float>(width) - kWindowSize.x) * 0.5f),
                      std::max(0.0f, (static_cast<float>(height) - kWindowSize.y) * 0.5f));

        auto window = std::make_unique<Window>(mFont, "Materials");
        window->setRect(Rect{pos, kWindowSize});
        Window* windowPtr = window.get();
        window->setOnClose([windowPtr]() {
            windowPtr->setVisible(false);
        });

        // --- Phase 1: register every previewable image with the shared atlas, and collect
        //     each row's caption/click-handler - deferring the row's final UVRect until the
        //     atlas is actually packed, below.
        DebugPreviewAtlas debugAtlas;

        std::vector<PendingRow> materialRows;
        for (const auto& material : resourceManager.getLoaded<IMaterialAsset>()) {
            auto [key, texture] = resolveMaterialTexture(material, resourceManager);
            glm::vec2 renderSize = kPreviewSize;
            if (texture) {
                renderSize = fitToBox(texture->getWidth(), texture->getHeight(), kPreviewSize);
                debugAtlas.addSource(
                    key, texture, glm::uvec2(static_cast<uint32_t>(renderSize.x), static_cast<uint32_t>(renderSize.y)));
            }
            materialRows.push_back(PendingRow{key, material->getPath().string(),
                                              [material, &renderer, &previewLayer, previewPanel]() {
                                                  previewLayer.previewMaterial(renderer, material);
                                                  previewLayer.setActive(true);
                                                  previewPanel->setVisible(true);
                                              },
                                              renderSize});
        }

        std::vector<PendingRow> textureRows;
        for (const auto& texture : resourceManager.getLoaded<ITextureAsset>()) {
            std::string key = texture->getPath().string();
            glm::vec2 renderSize = fitToBox(texture->getWidth(), texture->getHeight(), kPreviewSize);
            debugAtlas.addSource(key, texture,
                                 glm::uvec2(static_cast<uint32_t>(renderSize.x), static_cast<uint32_t>(renderSize.y)));
            textureRows.push_back(PendingRow{key, key,
                                             [texture, &renderer, &previewLayer, previewPanel]() {
                                                 previewLayer.previewTexture(renderer, [texture](IPipeline& pipeline) {
                                                     return texture->instantiate(pipeline, "diffuseTexture",
                                                                                 ITexture::Filter::Nearest);
                                                 });
                                                 previewLayer.setActive(true);
                                                 previewPanel->setVisible(true);
                                             },
                                             renderSize});
        }

        std::vector<PendingRow> atlasRows;
        for (const auto& atlas : resourceManager.getLoaded<ITextureAtlasAsset>()) {
            std::string key = atlas->getPath().string() + "#whole";
            // The atlas's own whole packed canvas, wrapped as a no-disk-backing texture
            // purely so it can be fed through the same addSource()/packTextures() path as
            // everything else - see ITextureAsset's in-memory constructor.
            auto wholeCanvas =
                std::make_shared<ITextureAsset>(atlas->getWidth(), atlas->getHeight(), ITexture::Format::RGBA8,
                                                *atlas->getPixels(), resourceManager.getImageDecoders());
            glm::vec2 renderSize = fitToBox(atlas->getWidth(), atlas->getHeight(), kAtlasPreviewSize);
            debugAtlas.addSource(key, wholeCanvas,
                                 glm::uvec2(static_cast<uint32_t>(renderSize.x), static_cast<uint32_t>(renderSize.y)));
            atlasRows.push_back(PendingRow{key, atlas->getPath().string(),
                                           [atlas, &renderer, &previewLayer, previewPanel]() {
                                               previewLayer.previewTexture(renderer, [atlas](IPipeline& pipeline) {
                                                   return atlas->instantiate(pipeline, "diffuseTexture",
                                                                             ITexture::Filter::Nearest);
                                               });
                                               previewLayer.setActive(true);
                                               previewPanel->setVisible(true);
                                           },
                                           renderSize});
        }

        std::vector<PendingRow> particleRows;
        for (const auto& emitter : resourceManager.getLoaded<IParticleEmitterAsset>()) {
            std::string key;
            glm::vec2 renderSize = kPreviewSize;
            if (auto textureAsset = emitter->getData()->textureAsset) {
                key = textureAsset->getPath().string();
                renderSize = fitToBox(textureAsset->getWidth(), textureAsset->getHeight(), kPreviewSize);
                debugAtlas.addSource(
                    key, textureAsset,
                    glm::uvec2(static_cast<uint32_t>(renderSize.x), static_cast<uint32_t>(renderSize.y)));
            }
            particleRows.push_back(PendingRow{key, emitter->getPath().string(),
                                              [emitter, &renderer, &previewLayer, previewPanel]() {
                                                  previewLayer.previewParticleEmitter(renderer, emitter);
                                                  previewLayer.setActive(true);
                                                  previewPanel->setVisible(true);
                                              },
                                              renderSize});
        }

        // --- Phase 2: pack, then resolve every row's final UVRect and hand the shared
        //     pipeline/texture to each section's PreviewListView.
        DebugPreviewAtlasHandle atlasHandle = debugAtlas.build(renderer);

        auto toEntries = [&](std::vector<PendingRow> rows) {
            std::vector<PreviewListView::Entry> entries;
            entries.reserve(rows.size());
            for (auto& row : rows) {
                PreviewListView::Entry entry;
                entry.caption = std::move(row.caption);
                entry.uvRect = row.atlasKey.empty() ? UVRect::identity() : debugAtlas.getRegion(row.atlasKey);
                entry.renderSize = row.renderSize;
                entry.onClick = std::move(row.onClick);
                entries.push_back(std::move(entry));
            }
            return entries;
        };

        Rect content = window->getContentRect();
        float cursorY = content.position.y;

        auto addSection = [&](const char* title, float listHeight, const glm::vec2& previewSize,
                              std::vector<PreviewListView::Entry> entries) {
            window->addChild(std::make_unique<Label>(mFont, title))
                ->setRect(
                    Rect{glm::vec2(content.position.x, cursorY), glm::vec2(content.size.x, kSectionLabelHeightPx)});
            cursorY += kSectionLabelHeightPx;

            Rect listRect{glm::vec2(content.position.x, cursorY), glm::vec2(content.size.x, listHeight)};
            window->addChild(
                std::make_unique<PreviewListView>(mFont, listRect, previewSize, std::move(entries), atlasHandle));
            cursorY += listHeight;
        };

        addSection("Materials", kMaterialsListHeightPx, kPreviewSize, toEntries(std::move(materialRows)));
        addSection("Textures", kTexturesListHeightPx, kPreviewSize, toEntries(std::move(textureRows)));
        addSection("Atlases", kAtlasesListHeightPx, kAtlasPreviewSize, toEntries(std::move(atlasRows)));
        addSection("Particles", kParticlesListHeightPx, kPreviewSize, toEntries(std::move(particleRows)));

        setRoot(std::move(window));
        mRoot->setVisible(false);
    }
};

} // namespace Aello::GUI
