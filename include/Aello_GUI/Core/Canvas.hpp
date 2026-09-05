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

/// @brief Owns the small set of screen-space pipelines every Aello_GUI widget
/// draws
///        with, and does the pixel<->NDC conversion RScreenQuad/RText need
/// @details Every widget's rect lives in pixel space (see Rect.hpp) - this is
/// the one
///          place that gets converted to Vulkan NDC, mirroring the conversion
///          Aello_Example's own PreviewPanelLayer/TextDemoLayer/AudioDemoLayer
///          each hand-roll individually (toNdcCenter/toNdcSize-style lambdas);
///          Canvas exists so every widget shares one implementation instead of
///          repeating it. makeRect()/makeText() build (but do not onInit())
///          renderables sized from a pixel-space Rect - the caller (a widget's
///          onAttach()) still owns calling onInit()/onDestroy() on the result,
///          same contract as any other Aello::IRenderable.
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

    /// @brief Get the main window's width, in pixels, this canvas's NDC
    /// conversion is
    ///        fixed against (see init())
    /// @details Needed by Window::performFreezeCapture() to size its capture
    ///          render target to match this canvas's own NDC space exactly.
    uint32_t getWindowWidth() const;

    /// @brief Get the main window's height, in pixels - see getWindowWidth()
    uint32_t getWindowHeight() const;

    /// @brief Update the cached window dimensions used for pixel<->NDC conversion
    /// @details Call after the window has actually been resized - typically from
    ///          GUILayer::onWindowResize(). Only updates the stored dimensions;
    ///          every already-attached widget's GPU geometry still needs to be
    ///          rebuilt afterward (e.g. via translate({0,0}) on each root
    ///          widget).
    /// @param windowWidth The main window's new width, in pixels
    /// @param windowHeight The main window's new height, in pixels
    void resize(uint32_t windowWidth, uint32_t windowHeight);

    /// @brief Convert a pixel-space point to Vulkan NDC (+X right, +Y down)
    /// @details Used for any pixel-space position - a quad's center (makeRect())
    /// as much
    ///          as a text baseline's origin (makeText()); the conversion itself
    ///          doesn't care what the point represents.
    /// @param pointPx The point, in pixels, relative to the window's top-left
    /// corner
    /// @return The equivalent NDC point
    glm::vec2 toNdcPoint(const glm::vec2& pointPx) const;

    /// @brief Convert a pixel-space width/height to a Vulkan NDC width/height
    /// @param sizePx The size, in pixels
    /// @return The equivalent NDC size
    glm::vec2 toNdcSize(const glm::vec2& sizePx) const;

    /// @brief Build (but do not onInit()) a solid-colored screen-space quad for a
    ///        pixel-space rect
    /// @param rectPx The rect, in pixel space, to build the quad from
    /// @return The built quad, drawn with getSolidPipeline() - bind it, set its
    ///         "color" push constant, then call its onRender()
    std::unique_ptr<RScreenQuad> makeRect(const Rect& rectPx) const;

    /// @brief Build (but do not onInit()) screen-space text anchored at a
    /// pixel-space
    ///        baseline origin
    /// @param font The font to sample glyphs from - must outlive the returned
    /// RText
    /// @param text The string to render
    /// @param baselineOriginPx The text's baseline start, in pixel space (see
    /// RText's
    ///                         own doc comment on baseline anchoring)
    /// @return The built text, drawn with getTextPipeline() - bind it, set its
    /// "tint"
    ///         push constant, then call its onRender()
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

    /// @brief Get the pipeline solid-colored widget chrome (panel/window
    /// backgrounds,
    ///        borders, sliders' tracks, etc.) draws with
    /// @details Returns the offscreen twin while beginCapture()/endCapture() is
    /// active
    ///          (see mOffscreenSolidPipeline's own doc comment) - transparent to
    ///          every widget's onPaint(), which always calls this same accessor
    ///          regardless of whether it's painting into the main pass or a
    ///          Window's capture pass.
    /// @return The solid-color pipeline
    IPipeline& getSolidPipeline() const;

    /// @brief Get the pipeline widget labels/text input draw with
    /// @details Returns the offscreen twin while beginCapture()/endCapture() is
    /// active -
    ///          see getSolidPipeline()'s own doc comment.
    /// @return The text pipeline
    IPipeline& getTextPipeline() const;

    /// @brief Get the pipeline a Window's drag-freeze quad is drawn with
    /// @return The drag-quad pipeline
    IPipeline& getDragQuadPipeline() const;

    /// @brief Whether beginCapture()/endCapture() is currently active
    /// @details A widget that draws through getSolidPipeline()/getTextPipeline()
    ///          needs nothing extra. A widget with its OWN separately-held
    ///          pipeline must check this itself and skip drawing while true,
    ///          since its pipeline's render pass won't match whatever
    ///          offscreen target is currently being captured into.
    /// @return True between beginCapture() and endCapture()
    bool isCapturing() const;

    /// @brief Build fresh offscreen twins of the solid/text pipelines against
    /// `target`,
    ///        and switch getSolidPipeline()/getTextPipeline() to return them, for
    ///        the duration of a Window's appearance-capture pass
    /// @details Call immediately before painting into an offscreen pass targeting
    ///          `target` (see Window::performFreezeCapture(), and
    ///          IRenderer::beginOffscreenPass()), and endCapture() immediately
    ///          after - every widget's onPaint() calls
    ///          getSolidPipeline()/getTextPipeline() itself, so nothing else
    ///          needs to change for a normal onPaint() call to render correctly
    ///          into an offscreen target instead of the main pass.
    /// @param renderer The renderer to create the offscreen pipelines against
    /// @param target The offscreen render target about to be painted into
    void beginCapture(IRenderer& renderer, IRenderTarget& target);

    /// @brief Switch getSolidPipeline()/getTextPipeline() back to their main-pass
    ///        pipelines, and release the offscreen twins built by beginCapture()
    void endCapture();

    /// @brief Build (but do not onInit()) a drag-freeze quad for a pixel-space
    /// rect
    /// @param rectPx The rect, in pixel space, the quad should initially cover
    /// @param uvRect The region of the bound capture texture to sample
    /// @return The built quad, drawn with getDragQuadPipeline() - bind it, set
    /// its
    ///         "offsetNdc" push constant, then call its onRender()
    std::unique_ptr<RScreenQuad> makeDragQuad(const Rect& rectPx, const UVRect& uvRect = UVRect::identity()) const;

    /// @brief Create a fresh, independent pipeline for drawing one arbitrary
    ///        texture as a screen-space quad (e.g. a debug asset-preview
    ///        thumbnail)
    /// @details Reuses the drag-freeze quad's shader pair
    ///          (aello_gui_screen_quad_vert + aello_gui_drag_quad_frag) but,
    ///          unlike getDragQuadPipeline(), returns a genuinely new
    ///          IRenderer::createPipeline() instance every call, so several
    ///          previews sampling different textures can coexist without
    ///          aliasing. Bind the caller's texture into the "dragTexture"
    ///          slot.
    /// @param renderer The renderer to create the pipeline against
    /// @return A new, independent pipeline instance
    std::shared_ptr<IPipeline> createTexturePreviewPipeline(IRenderer& renderer) const;
};

} // namespace Aello::GUI
