/**
 * @file Canvas.cpp
 * @author Shodan
 * @brief Implementation of Canvas
 * @version 0.1
 * @date 2026-08-06
 *
 * @copyright Copyright (c) 2026
 *
 */

#include "Aello_GUI/Core/Canvas.hpp"

#include <Aello/Renderer/IPipeline.hpp>
#include <Aello/Renderer/IRenderer.hpp>
#include <Aello/Renderer/IShader.hpp>

namespace Aello::GUI {

void Canvas::init(IRenderer& renderer, uint32_t windowWidth, uint32_t windowHeight, const IFontAsset& defaultFont) {
    mWindowWidth = windowWidth;
    mWindowHeight = windowHeight;

    auto screenVertexShader = renderer.loadShader(
        IShader::Stage::Vertex, AssetId{"shader.aello_gui_screen_quad_vert"}
    );
    auto solidFragmentShader = renderer.loadShader(
        IShader::Stage::Fragment, AssetId{"shader.aello_gui_screen_quad_solid_frag"}
    );
    auto textFragmentShader = renderer.loadShader(
        IShader::Stage::Fragment, AssetId{"shader.aello_gui_text_frag"}
    );

    mSolidPipelineDesc = PipelineDesc{}
        .withShader(screenVertexShader)
        .withShader(solidFragmentShader)
        .withBlendMode(BlendMode::Alpha)
        .withDepthTest(false)
        .withDepthWrite(false);
    mSolidPipeline = renderer.createPipeline(mSolidPipelineDesc);

    mTextPipelineDesc = PipelineDesc{}
        .withShader(screenVertexShader)
        .withShader(textFragmentShader)
        .withBlendMode(BlendMode::Alpha)
        .withDepthTest(false)
        .withDepthWrite(false);
    mTextPipeline = renderer.createPipeline(mTextPipelineDesc);
    mGlyphAtlasTexture = defaultFont.instantiate(*mTextPipeline, "glyphAtlas");

    auto dragQuadVertexShader = renderer.loadShader(
        IShader::Stage::Vertex, AssetId{"shader.aello_gui_drag_quad_vert"}
    );
    auto dragQuadFragmentShader = renderer.loadShader(
        IShader::Stage::Fragment, AssetId{"shader.aello_gui_drag_quad_frag"}
    );

    mDragQuadPipelineDesc = PipelineDesc{}
        .withShader(dragQuadVertexShader)
        .withShader(dragQuadFragmentShader)
        .withBlendMode(BlendMode::Alpha)
        .withDepthTest(false)
        .withDepthWrite(false);
    mDragQuadPipeline = renderer.createPipeline(mDragQuadPipelineDesc);
}

std::shared_ptr<IPipeline> Canvas::createTexturePreviewPipeline(IRenderer& renderer) const {
    auto vertexShader = renderer.loadShader(
        IShader::Stage::Vertex, AssetId{"shader.aello_gui_screen_quad_vert"}
    );
    auto fragmentShader = renderer.loadShader(
        IShader::Stage::Fragment, AssetId{"shader.aello_gui_drag_quad_frag"}
    );
    PipelineDesc desc = PipelineDesc{}
        .withShader(vertexShader)
        .withShader(fragmentShader)
        .withBlendMode(BlendMode::Alpha)
        .withDepthTest(false)
        .withDepthWrite(false);
    return renderer.createPipeline(desc);
}

void Canvas::beginCapture(IRenderer& renderer, IRenderTarget& target) {
    mOffscreenSolidPipelineDesc = mSolidPipelineDesc;
    mOffscreenSolidPipelineDesc.withCullMode(CullMode::None);
    mOffscreenSolidPipeline = renderer.createOffscreenPipeline(mOffscreenSolidPipelineDesc, target);

    mOffscreenTextPipelineDesc = mTextPipelineDesc;
    mOffscreenTextPipelineDesc.withCullMode(CullMode::None);
    mOffscreenTextPipeline = renderer.createOffscreenPipeline(mOffscreenTextPipelineDesc, target);
    mOffscreenTextPipeline->bindTexture("glyphAtlas", *mGlyphAtlasTexture);

    mCapturing = true;
}

void Canvas::endCapture() {
    mCapturing = false;
    mOffscreenSolidPipeline.reset();
    mOffscreenTextPipeline.reset();
}

uint32_t Canvas::getWindowWidth() const {
    return mWindowWidth;
}

uint32_t Canvas::getWindowHeight() const {
    return mWindowHeight;
}

void Canvas::resize(uint32_t windowWidth, uint32_t windowHeight) {
    mWindowWidth = windowWidth;
    mWindowHeight = windowHeight;
}

IPipeline& Canvas::getSolidPipeline() const {
    return mCapturing ? *mOffscreenSolidPipeline : *mSolidPipeline;
}

IPipeline& Canvas::getTextPipeline() const {
    return mCapturing ? *mOffscreenTextPipeline : *mTextPipeline;
}

IPipeline& Canvas::getDragQuadPipeline() const {
    return *mDragQuadPipeline;
}

bool Canvas::isCapturing() const {
    return mCapturing;
}

std::unique_ptr<RScreenQuad> Canvas::makeDragQuad(const Rect& rectPx, const UVRect& uvRect) const {
    return std::make_unique<RScreenQuad>(
        mDragQuadPipeline->getDescriptor(), toNdcPoint(rectPx.center()),
        toNdcSize(rectPx.size), uvRect
    );
}

glm::vec2 Canvas::toNdcPoint(const glm::vec2& pointPx) const {
    return glm::vec2((pointPx.x / static_cast<float>(mWindowWidth)) * 2.0f - 1.0f,
                     (pointPx.y / static_cast<float>(mWindowHeight)) * 2.0f - 1.0f);
}

glm::vec2 Canvas::toNdcSize(const glm::vec2& sizePx) const {
    return glm::vec2((sizePx.x / static_cast<float>(mWindowWidth)) * 2.0f,
                     (sizePx.y / static_cast<float>(mWindowHeight)) * 2.0f);
}

std::unique_ptr<RScreenQuad> Canvas::makeRect(const Rect& rectPx) const {
    return std::make_unique<RScreenQuad>(
        getSolidPipeline().getDescriptor(), toNdcPoint(rectPx.center()),
        toNdcSize(rectPx.size)
    );
}

std::unique_ptr<RText> Canvas::makeText(
    const IFontAsset& font, std::string_view text,
    const glm::vec2& baselineOriginPx
) const {
    glm::vec2 ndcPerPixel(2.0f / static_cast<float>(mWindowWidth), 2.0f / static_cast<float>(mWindowHeight));
    return std::make_unique<RText>(
        getTextPipeline().getDescriptor(), font, text, toNdcPoint(baselineOriginPx),
        ndcPerPixel
    );
}

float Canvas::measureTextWidth(const IFontAsset& font, std::string_view text) {
    float width = 0.0f;
    for (char codepoint : text) {
        if (std::optional<GlyphInfo> glyph = font.findGlyph(codepoint)) {
            width += glyph->advancePx;
        }
    }
    return width;
}

} // namespace Aello::GUI
