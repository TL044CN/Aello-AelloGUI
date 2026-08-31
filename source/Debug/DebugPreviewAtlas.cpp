/**
 * @file DebugPreviewAtlas.cpp
 * @author Shodan
 * @brief Implementation of DebugPreviewAtlas
 * @version 0.1
 * @date 2026-08-18
 *
 * @copyright Copyright (c) 2026
 *
 */
#include "Aello_GUI/Debug/DebugPreviewAtlas.hpp"

#include <Aello/Renderer/IPipeline.hpp>
#include <Aello/Renderer/IRenderer.hpp>
#include <Aello/Renderer/IShader.hpp>
#include <Aello/Renderer/PipelineDesc.hpp>
#include <Aello/Resource/ImageDecoderRegistry.hpp>
#include <Aello/Resource/TextureAtlasPacking.hpp>

#include <algorithm>
#include <cstring>

namespace Aello::GUI {

namespace {

/// @brief Nearest-neighbor resize - these are small debug thumbnails, not production
///        assets, so a cheap, dependency-free resize is enough
std::vector<uint8_t> resizeRGBA8(const std::vector<uint8_t>& src, uint32_t srcWidth, uint32_t srcHeight,
                                 uint32_t dstWidth, uint32_t dstHeight) {
    std::vector<uint8_t> dst(static_cast<size_t>(dstWidth) * dstHeight * 4);
    for (uint32_t y = 0; y < dstHeight; ++y) {
        uint32_t srcY = std::min(srcHeight - 1, (y * srcHeight) / dstHeight);
        for (uint32_t x = 0; x < dstWidth; ++x) {
            uint32_t srcX = std::min(srcWidth - 1, (x * srcWidth) / dstWidth);
            size_t srcIndex = (static_cast<size_t>(srcY) * srcWidth + srcX) * 4;
            size_t dstIndex = (static_cast<size_t>(y) * dstWidth + x) * 4;
            std::memcpy(&dst[dstIndex], &src[srcIndex], 4);
        }
    }
    return dst;
}

} // namespace

void DebugPreviewAtlas::addSource(const std::string& key, const std::shared_ptr<ITextureAsset>& source,
                                  const glm::uvec2& size) {
    if (not source || not mRegisteredKeys.insert(key).second) return;

    auto resized = resizeRGBA8(*source->getPixels(), source->getWidth(), source->getHeight(), size.x, size.y);
    static ImageDecoderRegistry noDecoders; ///< Never used - this asset has no disk backing
    auto downscaled =
        std::make_shared<ITextureAsset>(size.x, size.y, ITexture::Format::RGBA8, std::move(resized), noDecoders);
    mSources.push_back(PackSource{key, std::move(downscaled)});
}

DebugPreviewAtlasHandle DebugPreviewAtlas::build(IRenderer& renderer) {
    if (mSources.empty()) return DebugPreviewAtlasHandle{};

    PackedAtlas packed = packTextures(mSources);
    mRegions = std::move(packed.regions);

    // Same shader pair Canvas::createTexturePreviewPipeline() uses, reused directly here
    // rather than through a Canvas& - this method touches no Canvas state, and a live
    // Canvas doesn't exist yet at the point in app startup this is called from.
    auto vertexShader = renderer.loadShader(IShader::Stage::Vertex, AssetId{"shader.aello_gui_screen_quad_vert"});
    auto fragmentShader = renderer.loadShader(IShader::Stage::Fragment, AssetId{"shader.aello_gui_drag_quad_frag"});
    PipelineDesc desc = PipelineDesc{}
                            .withShader(vertexShader)
                            .withShader(fragmentShader)
                            .withBlendMode(BlendMode::Alpha)
                            .withDepthTest(false)
                            .withDepthWrite(false);

    DebugPreviewAtlasHandle handle;
    handle.pipeline = renderer.createPipeline(desc);
    handle.texture = handle.pipeline->createTexture("dragTexture", packed.width, packed.height, ITexture::Format::RGBA8,
                                                    packed.pixels, ITexture::Filter::Nearest);
    return handle;
}

UVRect DebugPreviewAtlas::getRegion(const std::string& key) const {
    auto it = mRegions.find(key);
    return it != mRegions.end() ? it->second : UVRect::identity();
}

} // namespace Aello::GUI
