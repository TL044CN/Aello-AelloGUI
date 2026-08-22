/**
 * @file MaterialDebugWindow.cpp
 * @author Shodan
 * @brief F2 debug menu window previewing every loaded material/texture/atlas
 * @version 0.1
 * @date 2026-08-23
 *
 * @copyright Copyright (c) 2026
 *
 */
#include "Aello_GUI/Debug/MaterialDebugWindow.hpp"

#include "Aello_GUI/Debug/AssetPreviewLayer.hpp"

#include <Aello/Platform/Vulkan/VulkanTexture.hpp>
#include <Aello/Renderer/IPipeline.hpp>
#include <Aello/Renderer/IRenderer.hpp>
#include <Aello/Resource/IMaterialAsset.hpp>
#include <Aello/Resource/IParticleEmitterAsset.hpp>
#include <Aello/Resource/ITextureAsset.hpp>
#include <Aello/Resource/ITextureAtlasAsset.hpp>
#include <Aello/Resource/ResourceManager.hpp>

#include <imgui.h>

#include <backends/imgui_impl_vulkan.h>

#include <algorithm>
#include <utility>

namespace {

/// @brief Largest size that fits within `box` while preserving `pixelWidth`/
///        `pixelHeight`'s own aspect ratio - used both as addSource()'s
///        downscale target (so packed pixels aren't pre-distorted) and as the
///        row's actual on-screen render size
glm::vec2 fitToBox(uint32_t pixelWidth, uint32_t pixelHeight, const glm::vec2& box) {
    if (pixelWidth == 0 || pixelHeight == 0) return box;
    float scale = std::min(box.x / static_cast<float>(pixelWidth), box.y / static_cast<float>(pixelHeight));
    return glm::vec2(static_cast<float>(pixelWidth), static_cast<float>(pixelHeight)) * scale;
}

/// @brief Resolve a material's "diffuseTexture" binding into a packable texture plus a
///        dedup key - either the direct file it names, or a cropped copy of the atlas
///        region it references (see ITextureAtlasAsset::extractRegion())
/// @return {key, texture} - texture is null (and key empty) if the material declares no
///         diffuseTexture binding
std::pair<std::string, std::shared_ptr<Aello::ITextureAsset>>
resolveMaterialTexture(const std::shared_ptr<Aello::IMaterialAsset>& material,
                       Aello::ResourceManager& resourceManager) {
    auto texturePaths = material->getTexturePaths();
    auto atlasRefs = material->getAtlasTextureRefs();
    if (auto it = texturePaths.find("diffuseTexture"); it != texturePaths.end()) {
        return {it->second, resourceManager.load<Aello::ITextureAsset>(it->second)};
    }
    if (auto it = atlasRefs.find("diffuseTexture"); it != atlasRefs.end() && it->second.atlas.has_value()) {
        std::string atlasPath = *it->second.atlas;
        auto atlasAsset = resourceManager.load<Aello::ITextureAtlasAsset>(atlasPath);
        if (it->second.region) {
            std::string key = atlasPath + "#region:" + *it->second.region;
            return {key, atlasAsset->extractRegion(*it->second.region)};
        }
    }
    return {std::string(), nullptr};
}

} // namespace

namespace Aello::GUI {

MaterialDebugWindow::MaterialDebugWindow(ResourceManager& resourceManager, IRenderer& renderer,
                                         AssetPreviewLayer& previewLayer, std::function<void()> openPreview) {
    // --- Phase 1: register every previewable image with the shared atlas, and collect
    //     each row's caption/click-handler/render size - deferring the row's final
    //     UVRect until the atlas is actually packed, in Phase 2 below.
    struct PendingRow {
        std::string atlasKey;
        std::string caption;
        std::function<void()> onClick;
        glm::vec2 renderSize;
    };

    DebugPreviewAtlas debugAtlas;

    std::vector<PendingRow> materialRows;
    for (const auto& material : resourceManager.getLoaded<IMaterialAsset>()) {
        auto [key, texture] = resolveMaterialTexture(material, resourceManager);
        glm::vec2 renderSize = kPreviewSize;
        if (texture) {
            renderSize = fitToBox(texture->getWidth(), texture->getHeight(), kPreviewSize);
            debugAtlas.addSource(key, texture,
                                 glm::uvec2(static_cast<uint32_t>(renderSize.x), static_cast<uint32_t>(renderSize.y)));
        }
        materialRows.push_back(PendingRow{key, material->getPath().string(),
                                          [material, &renderer, &previewLayer, openPreview]() {
                                              previewLayer.previewMaterial(renderer, material);
                                              previewLayer.setActive(true);
                                              openPreview();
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
                                         [texture, &renderer, &previewLayer, openPreview]() {
                                             previewLayer.previewTexture(renderer, [texture](IPipeline& pipeline) {
                                                 return texture->instantiate(pipeline, "diffuseTexture",
                                                                             ITexture::Filter::Nearest);
                                             });
                                             previewLayer.setActive(true);
                                             openPreview();
                                         },
                                         renderSize});
    }

    std::vector<PendingRow> atlasRows;
    for (const auto& atlas : resourceManager.getLoaded<ITextureAtlasAsset>()) {
        std::string key = atlas->getPath().string() + "#whole";
        auto wholeCanvas =
            std::make_shared<ITextureAsset>(atlas->getWidth(), atlas->getHeight(), ITexture::Format::RGBA8,
                                            *atlas->getPixels(), resourceManager.getImageDecoders());
        glm::vec2 renderSize = fitToBox(atlas->getWidth(), atlas->getHeight(), kAtlasPreviewSize);
        debugAtlas.addSource(key, wholeCanvas,
                             glm::uvec2(static_cast<uint32_t>(renderSize.x), static_cast<uint32_t>(renderSize.y)));
        atlasRows.push_back(PendingRow{key, atlas->getPath().string(),
                                       [atlas, &renderer, &previewLayer, openPreview]() {
                                           previewLayer.previewTexture(renderer, [atlas](IPipeline& pipeline) {
                                               return atlas->instantiate(pipeline, "diffuseTexture",
                                                                         ITexture::Filter::Nearest);
                                           });
                                           previewLayer.setActive(true);
                                           openPreview();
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
            debugAtlas.addSource(key, textureAsset,
                                 glm::uvec2(static_cast<uint32_t>(renderSize.x), static_cast<uint32_t>(renderSize.y)));
        }
        particleRows.push_back(PendingRow{key, emitter->getPath().string(),
                                          [emitter, &renderer, &previewLayer, openPreview]() {
                                              previewLayer.previewParticleEmitter(renderer, emitter);
                                              previewLayer.setActive(true);
                                              openPreview();
                                          },
                                          renderSize});
    }

    // --- Phase 2: pack, then resolve every row's final UVRect.
    mAtlasHandle = debugAtlas.build(renderer);

    auto toRows = [&](std::vector<PendingRow> pending) {
        std::vector<Row> rows;
        rows.reserve(pending.size());
        for (auto& p : pending) {
            rows.push_back(Row{std::move(p.caption),
                               p.atlasKey.empty() ? UVRect::identity() : debugAtlas.getRegion(p.atlasKey), p.renderSize,
                               std::move(p.onClick)});
        }
        return rows;
    };

    mMaterialRows = toRows(std::move(materialRows));
    mTextureRows = toRows(std::move(textureRows));
    mAtlasRows = toRows(std::move(atlasRows));
    mParticleRows = toRows(std::move(particleRows));
}

void MaterialDebugWindow::drawSection(const char* title, const std::vector<Row>& rows, const glm::vec2& previewSize) {
    ImGui::SeparatorText(title);
    ImGui::BeginChild(title, ImVec2(0.0f, previewSize.y + 16.0f), false, ImGuiWindowFlags_HorizontalScrollbar);
    bool first = true;
    for (const Row& row : rows) {
        if (not first) ImGui::SameLine();
        first = false;

        ImGui::BeginGroup();
        ImVec2 uv0(row.uv.offset.x, row.uv.offset.y);
        ImVec2 uv1(row.uv.offset.x + row.uv.scale.x, row.uv.offset.y + row.uv.scale.y);
        ImGui::Image(reinterpret_cast<ImTextureID>(mAtlasTextureId), ImVec2(row.renderSize.x, row.renderSize.y), uv0,
                     uv1);
        if (ImGui::IsItemClicked() && row.onClick) row.onClick();
        if (ImGui::IsItemHovered()) ImGui::SetTooltip("%s", row.caption.c_str());
        ImGui::EndGroup();
    }
    ImGui::EndChild();
}

void MaterialDebugWindow::draw() {
    if (not mOpen) return;

    // Lazy: ImGuiLayer's Vulkan backend isn't initialized yet at construction
    // time (every debug window is built before the app's onAttach() loop runs)
    // - see this class's own doc comment.
    if (mAtlasTextureId == VK_NULL_HANDLE) {
        auto& vulkanTexture = dynamic_cast<VulkanTexture&>(*mAtlasHandle.texture);
        mAtlasTextureId = ImGui_ImplVulkan_AddTexture(vulkanTexture.getSampler(), vulkanTexture.getImageView(),
                                                      VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL);
    }

    ImGui::SetNextWindowSize(ImVec2(640.0f, 520.0f), ImGuiCond_FirstUseEver);
    if (ImGui::Begin("Materials", &mOpen)) {
        drawSection("Materials", mMaterialRows, kPreviewSize);
        drawSection("Textures", mTextureRows, kPreviewSize);
        drawSection("Atlases", mAtlasRows, kAtlasPreviewSize);
        drawSection("Particles", mParticleRows, kPreviewSize);
    }
    ImGui::End();
}

} // namespace Aello::GUI
