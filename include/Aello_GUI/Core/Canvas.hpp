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
    /// @details A Vulkan pipeline is bound to whichever render pass it was built
    ///          against, so mSolidPipeline/mTextPipeline (built for the main
    ///          pass) can't draw into an offscreen render target. Built fresh,
    ///          per capture, in beginCapture() against the actual target being
    ///          captured into (rather than once at init() against some other
    ///          placeholder target and reused across every later target) -
    ///          deliberately not relying on Vulkan render pass *compatibility*
    ///          rules to reuse a pipeline across two independently created
    ///          VulkanColorRenderTarget instances, which is unverified here and
    ///          not worth the risk for a once-per-drag (not once-per-frame) cost.
    ///
    ///          MUST use a distinct PipelineDesc hash from mSolidPipelineDesc/
    ///          mTextPipelineDesc (see beginCapture()'s
    ///          .withCullMode(CullMode::None) - without it these would hash
    ///          identically, same shaders/flags, and silently collide in
    ///          IRenderer::mPipelines, which keys purely by PipelineDesc::hash()
    ///          with no render-pass awareness). Keep this in mind if
    ///          mSolidPipelineDesc/mTextPipelineDesc ever start setting a cull
    ///          mode of their own - it would re-collide with these.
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
    /// @details Shaders are loaded from "shaders/aello_gui_*.spv" - the fixed
    /// output path
    ///          aello_gui_add_shaders() (see
    ///          submodules/Aello_GUI/CMakeFiles/shaders.cmake) compiles
    ///          Aello_GUI's bundled shaders/ sources to in a consuming app's own
    ///          build output, alongside the app's own compiled shaders.
    ///
    ///          `defaultFont` exists because of a hard constraint, not a design
    ///          choice: Aello::IFontAsset::instantiate() binds a font's glyph
    ///          atlas into ONE pipeline's single set=1 descriptor slot (see its
    ///          own doc comment, and Aello_Example's
    ///          PreviewPanelLayer/AudioDemoLayer, which each sidestep this by
    ///          giving every distinct font its own separate pipeline). Since
    ///          every Aello_GUI widget shares this one Canvas's one text
    ///          pipeline, they currently all render with whichever single font
    ///          was instantiated here - every widget in a given GUILayer must use
    ///          the same Aello::IFontAsset. Supporting more than one
    ///          simultaneously-visible font would mean a text pipeline per
    ///          distinct font, which is a real future extension, not something
    ///          this first pass needs.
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
    /// render
    ///          target to match this canvas's own NDC space exactly (see that
    ///          method's own doc comment on why a differently-sized capture
    ///          target would put every widget's already-baked NDC geometry in the
    ///          wrong place).
    uint32_t getWindowWidth() const {
        return mWindowWidth;
    }

    /// @brief Get the main window's height, in pixels - see getWindowWidth()
    uint32_t getWindowHeight() const {
        return mWindowHeight;
    }

    /// @brief Update the cached window dimensions used for pixel<->NDC conversion
    /// @details Call after the window has actually been resized - typically from
    ///          GUILayer::onWindowResize(). Only updates the stored dimensions;
    ///          every already-attached widget's GPU geometry (built from a
    ///          now-stale conversion) still needs to be rebuilt afterward - see
    ///          IWidget::setRect()'s own doc comment (calling translate({0,0}) on
    ///          each root widget is the simplest way to force that, since it
    ///          recurses into every descendant).
    /// @param windowWidth The main window's new width, in pixels
    /// @param windowHeight The main window's new height, in pixels
    void resize(uint32_t windowWidth, uint32_t windowHeight) {
        mWindowWidth = windowWidth;
        mWindowHeight = windowHeight;
    }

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
    /// @details Aello::IFontAsset exposes per-glyph advance (see
    /// Aello::GlyphInfo) but no
    ///          whole-string measurement of its own - needed here to center a
    ///          label within a Button/Window title bar. Characters outside the
    ///          font's rasterized range are silently skipped, same as
    ///          Aello::RText itself.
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
    IPipeline& getSolidPipeline() const {
        return mCapturing ? *mOffscreenSolidPipeline : *mSolidPipeline;
    }

    /// @brief Get the pipeline widget labels/text input draw with
    /// @details Returns the offscreen twin while beginCapture()/endCapture() is
    /// active -
    ///          see getSolidPipeline()'s own doc comment.
    /// @return The text pipeline
    IPipeline& getTextPipeline() const {
        return mCapturing ? *mOffscreenTextPipeline : *mTextPipeline;
    }

    /// @brief Get the pipeline a Window's drag-freeze quad is drawn with
    /// @return The drag-quad pipeline
    IPipeline& getDragQuadPipeline() const {
        return *mDragQuadPipeline;
    }

    /// @brief Whether beginCapture()/endCapture() is currently active
    /// @details A widget that draws through getSolidPipeline()/getTextPipeline()
    ///          needs nothing extra - those already switch automatically. A
    ///          widget with its OWN separately-held pipeline (e.g. a debug
    ///          texture preview, built once against the main pass only) must
    ///          check this itself and skip drawing while true, since its
    ///          pipeline's render pass won't match whatever offscreen target
    ///          is currently being captured into - see
    ///          Aello_GUI/Debug/TexturePreviewWidget.cpp for the concrete case
    ///          this was added for.
    /// @return True between beginCapture() and endCapture()
    bool isCapturing() const {
        return mCapturing;
    }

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
    /// @param uvRect The region of the bound capture texture to sample - see
    ///               Window::performFreezeCapture()'s own doc comment on why this
    ///               is a sub-rect of a full-window-sized capture, not the whole
    ///               texture
    /// @return The built quad, drawn with getDragQuadPipeline() - bind it, set
    /// its
    ///         "offsetNdc" push constant, then call its onRender()
    std::unique_ptr<RScreenQuad> makeDragQuad(const Rect& rectPx, const UVRect& uvRect = UVRect::identity()) const {
        return std::make_unique<RScreenQuad>(mDragQuadPipelineDesc, toNdcPoint(rectPx.center()), toNdcSize(rectPx.size),
                                             uvRect);
    }

    /// @brief Create a fresh, independent pipeline for drawing one arbitrary
    ///        texture as a screen-space quad (e.g. a debug asset-preview
    ///        thumbnail)
    /// @details Reuses the same shader pair as the drag-freeze quad
    ///          (aello_gui_screen_quad_vert + aello_gui_drag_quad_frag, whose
    ///          fragment stage is already just "sample one arbitrary bound
    ///          texture", no drag-specific logic) rather than compiling new
    ///          HLSL - but unlike getDragQuadPipeline(), returns a genuinely
    ///          new IRenderer::createPipeline() instance every call, so
    ///          several previews sampling different textures can coexist
    ///          without aliasing (see RScreenQuad's resolved-pipeline
    ///          constructor). Bind the caller's texture into the "dragTexture"
    ///          slot (the frag shader's own binding name).
    /// @param renderer The renderer to create the pipeline against
    /// @return A new, independent pipeline instance
    std::shared_ptr<IPipeline> createTexturePreviewPipeline(IRenderer& renderer) const;
};

} // namespace Aello::GUI
