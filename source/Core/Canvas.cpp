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

#include <Aello/Renderer/IRenderer.hpp>
#include <Aello/Renderer/IShader.hpp>

namespace Aello::GUI {

void Canvas::init(IRenderer& renderer, uint32_t windowWidth, uint32_t windowHeight, const IFontAsset& defaultFont) {
    mWindowWidth = windowWidth;
    mWindowHeight = windowHeight;

    auto screenVertexShader = renderer.loadShader(IShader::Stage::Vertex, "shaders/aello_gui_screen_quad_vert.spv");
    auto solidFragmentShader =
        renderer.loadShader(IShader::Stage::Fragment, "shaders/aello_gui_screen_quad_solid_frag.spv");
    auto textFragmentShader = renderer.loadShader(IShader::Stage::Fragment, "shaders/aello_gui_text_frag.spv");

    // Depth test/write off - GUI chrome is a screen-space overlay drawn after the rest
    // of a frame's content, meant to composite on top of it unconditionally, not
    // participate in the main pass's depth buffer (same reasoning as
    // PreviewPanelLayer's/TextDemoLayer's own screen-space pipelines). Alpha blending
    // (rather than TextDemoLayer's/PreviewPanelLayer's plain BlendMode::None for their
    // own opaque chrome) so a widget can choose to be semi-transparent - a fully opaque
    // push-constant alpha of 1.0 renders identically either way.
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

    // Every RText drawn through mTextPipeline samples this one bound atlas - see this
    // method's own doc comment on why there's exactly one, for the whole Canvas.
    mGlyphAtlasTexture = defaultFont.instantiate(*mTextPipeline, "glyphAtlas");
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
    return std::make_unique<RScreenQuad>(mSolidPipelineDesc, toNdcPoint(rectPx.center()), toNdcSize(rectPx.size));
}

std::unique_ptr<RText> Canvas::makeText(const IFontAsset& font, std::string_view text,
                                        const glm::vec2& baselineOriginPx) const {
    glm::vec2 ndcPerPixel(2.0f / static_cast<float>(mWindowWidth), 2.0f / static_cast<float>(mWindowHeight));
    return std::make_unique<RText>(mTextPipelineDesc, font, text, toNdcPoint(baselineOriginPx), ndcPerPixel);
}

float Canvas::measureTextWidth(const IFontAsset& font, std::string_view text) {
    float width = 0.0f;
    for (char codepoint : text) {
        if (const GlyphInfo* glyph = font.findGlyph(codepoint)) {
            width += glyph->advancePx;
        }
    }
    return width;
}

} // namespace Aello::GUI
