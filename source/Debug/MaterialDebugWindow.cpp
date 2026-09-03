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
#include <Aello/Resource/AssetId.hpp>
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
    auto bindings = material->getTextureBindings();
    auto it = bindings.find("diffuseTexture");
    if (it == bindings.end()) return {std::string(), nullptr};

    if (const auto* ds = std::get_if<Aello::MaterialTextureBinding::DirectSource>(&it->second.source)) {
        return {ds->ref, resourceManager.load<Aello::ITextureAsset>(Aello::AssetId::fromString(ds->ref))};
    }
    if (const auto* ref = std::get_if<Aello::AtlasTextureRef>(&it->second.source); ref && ref->atlas.has_value()) {
        std::string atlasPath = *ref->atlas;
        auto atlasAsset = resourceManager.load<Aello::ITextureAtlasAsset>(Aello::AssetId::fromString(atlasPath));
        if (ref->region) {
            std::string key = atlasPath + "#region:" + *ref->region;
            return {key, atlasAsset->extractRegion(*ref->region)};
        }
    }
    return {std::string(), nullptr};
}

} // namespace

namespace Aello::GUI {

MaterialDebugWindow::MaterialDebugWindow(ResourceManager& resourceManager, IRenderer& renderer,
                                         AssetPreviewLayer& previewLayer, std::function<void()> openPreview) {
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
