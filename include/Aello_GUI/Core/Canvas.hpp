/**
 * @file Canvas.hpp
 * @author Shodan
 * @brief Shared drawing resources (pipelines, pixel<->NDC conversion) every
 * widget paints with
 * @version 0.1
 * @date 2026-08-06
 *
 * @copyright Copyright (c) 2026
 *
 */

#pragma once

#include "Aello_GUI/Core/Rect.hpp"

#include <Aello/Renderer/ITexture.hpp>
#include <Aello/Renderer/PipelineDesc.hpp>
#include <Aello/Renderer/Renderables/ScreenQuadRenderable.hpp>
#include <Aello/Renderer/Renderables/TextRenderable.hpp>
#include <Aello/Renderer/Renderer_fwd.hpp>
#include <Aello/Resource/IFontAsset.hpp>

#include <glm/glm.hpp>

#include <cstdint>
#include <memory>
#include <string_view>

namespace Aello::GUI {

/// @brief Owns screen-space pipelines for widgets and converts between pixel space and Vulkan NDC.
/// @details The caller owns the lifetime of renderables returned by makeRect() and makeText(), same as any
/// Aello::IRenderable.
/// @ingroup cpp_api
class Canvas {
private:
    uint32_t mWindowWidth = 0;
    uint32_t mWindowHeight = 0;

    PipelineDesc mSolidPipelineDesc;
    std::shared_ptr<IPipeline> mSolidPipeline;

    PipelineDesc mTextPipelineDesc;
    std::shared_ptr<IPipeline> mTextPipeline;

    /// @brief The glyph atlas texture bound into mTextPipeline's "glyphAtlas"
    /// slot - see
    ///        init()'s own doc comment on why there is exactly one, for the whole
    ///        Canvas
    std::unique_ptr<ITexture> mGlyphAtlasTexture;

    /// @brief Offscreen-pass-compatible twins of mSolidPipeline/mTextPipeline,
    /// used only
    ///        while capturing a Window's appearance for drag-freeze (see
    ///        beginCapture())
    /// @details Built fresh, per capture, in beginCapture() against the actual
    ///          target being captured into. MUST use a distinct PipelineDesc
    ///          hash from mSolidPipelineDesc/mTextPipelineDesc (see
    ///          beginCapture()'s .withCullMode(CullMode::None)) - otherwise
    ///          they would hash identically and silently collide in
    ///          IRenderer::mPipelines, which has no render-pass awareness.
    PipelineDesc mOffscreenSolidPipelineDesc;
    std::shared_ptr<IPipeline> mOffscreenSolidPipeline;
    PipelineDesc mOffscreenTextPipelineDesc;
    std::shared_ptr<IPipeline> mOffscreenTextPipeline;

    /// @brief Pipeline a Window's drag-freeze quad is drawn with - samples an
    /// arbitrary
    ///        captured texture (see Window::performFreezeCapture()) rather than a
    ///        fixed glyph atlas or push-constant color
    PipelineDesc mDragQuadPipelineDesc;
    std::shared_ptr<IPipeline> mDragQuadPipeline;

    /// @brief True between beginCapture()/endCapture() - see
    /// getSolidPipeline()/getTextPipeline()
    bool mCapturing = false;

public:
    /// @brief Load Aello_GUI's bundled chrome shaders, create this canvas's
    /// pipelines,
    ///        and bind `defaultFont`'s glyph atlas into the shared text pipeline
    /// @details Shaders are loaded by AssetId ("shader.aello_gui_*"), resolved
    ///          through the renderer's ResourceManager.
    ///
    ///          `defaultFont`'s glyph atlas is bound into this canvas's ONE
    ///          text pipeline (Aello::IFontAsset::instantiate() binds into a
    ///          single set=1 slot) - every widget drawn through this canvas
    ///          must use the same Aello::IFontAsset. Supporting more than one
    ///          simultaneously-visible font would need a text pipeline per
    ///          font.
    /// @param renderer The renderer to create pipelines against
    /// @param windowWidth The main window's width, in pixels - used only for
    /// pixel<->NDC
    ///                     conversion
    /// @param windowHeight The main window's height, in pixels
    /// @param defaultFont The font every widget drawn through this canvas renders
    /// text
    ///                     with - must outlive this canvas
    void init(IRenderer& renderer, uint32_t windowWidth, uint32_t windowHeight, const IFontAsset& defaultFont);

    uint32_t getWindowWidth() const;

    uint32_t getWindowHeight() const;

    /// @brief Update the cached window dimensions used for pixel<->NDC conversion
    /// @details Call when the window is resized. Only updates the stored dimensions; already-attached widgets' GPU
    /// geometry must be rebuilt afterward.
    /// @param windowWidth The main window's new width, in pixels
    /// @param windowHeight The main window's new height, in pixels
    void resize(uint32_t windowWidth, uint32_t windowHeight);

    /// @brief Convert a pixel-space point to Vulkan NDC.
    /// @param pointPx The point, in pixels, relative to the window's top-left corner
    /// @return The equivalent NDC point
    glm::vec2 toNdcPoint(const glm::vec2& pointPx) const;

    /// @brief Convert a pixel-space width/height to a Vulkan NDC width/height
    /// @param sizePx The size, in pixels
    /// @return The equivalent NDC size
    glm::vec2 toNdcSize(const glm::vec2& sizePx) const;

    /// @brief Build a solid-colored screen-space quad for a pixel-space rect.
    /// @details Does not call onInit() on the returned quad.
    /// @param rectPx The rect, in pixel space, to build the quad from
    /// @return The built quad, drawn with getSolidPipeline()
    std::unique_ptr<RScreenQuad> makeRect(const Rect& rectPx) const;

    /// @brief Build screen-space text anchored at a pixel-space baseline origin.
    /// @details Does not call onInit() on the returned text.
    /// @param font The font to sample glyphs from; must outlive the returned RText
    /// @param text The string to render
    /// @param baselineOriginPx The text baseline start, in pixel space
    /// @return The built text, drawn with getTextPipeline()
    std::unique_ptr<RText> makeText(const IFontAsset& font, std::string_view text,
                                    const glm::vec2& baselineOriginPx) const;

    /// @brief Measure a string's rendered width, in pixels, at its rasterized
    /// size
    /// @details Characters outside the font's rasterized range are silently
    ///          skipped, same as Aello::RText itself.
    /// @param font The font `text` would be rendered with
    /// @param text The string to measure
    /// @return The string's total advance width, in pixels
    static float measureTextWidth(const IFontAsset& font, std::string_view text);

    IPipeline& getSolidPipeline() const;

    IPipeline& getTextPipeline() const;

    IPipeline& getDragQuadPipeline() const;

    bool isCapturing() const;

    /// @brief Build offscreen pipeline twins and switch getSolidPipeline() and getTextPipeline() to return them.
    /// @details Call before painting an offscreen pass. Call endCapture() immediately after.
    /// @param renderer The renderer to create the offscreen pipelines against
    /// @param target The offscreen render target about to be painted into
    void beginCapture(IRenderer& renderer, IRenderTarget& target);

    void endCapture();

    /// @brief Build a drag-freeze quad for a pixel-space rect.
    /// @details Does not call onInit() on the returned quad.
    /// @param rectPx The rect, in pixel space, the quad should initially cover
    /// @param uvRect The region of the bound capture texture to sample
    /// @return The built quad, drawn with getDragQuadPipeline()
    std::unique_ptr<RScreenQuad> makeDragQuad(const Rect& rectPx, const UVRect& uvRect = UVRect::identity()) const;

    /// @brief Create a new pipeline for drawing one arbitrary texture as a screen-space quad.
    /// @details Unlike getDragQuadPipeline(), returns a new instance each call. Bind the caller's texture into the
    /// "dragTexture" slot.
    /// @param renderer The renderer to create the pipeline against
    /// @return A new, independent pipeline instance
    std::shared_ptr<IPipeline> createTexturePreviewPipeline(IRenderer& renderer) const;
};

} // namespace Aello::GUI
