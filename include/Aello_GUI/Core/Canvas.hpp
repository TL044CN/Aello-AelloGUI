/**
 * @file Canvas.hpp
 * @author Shodan
 * @brief Shared drawing resources (pipelines, pixel<->NDC conversion) every widget paints with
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

/// @brief Owns the small set of screen-space pipelines every Aello_GUI widget draws
///        with, and does the pixel<->NDC conversion RScreenQuad/RText need
/// @details Every widget's rect lives in pixel space (see Rect.hpp) - this is the one
///          place that gets converted to Vulkan NDC, mirroring the conversion
///          Aello_Example's own PreviewPanelLayer/TextDemoLayer/AudioDemoLayer each
///          hand-roll individually (toNdcCenter/toNdcSize-style lambdas); Canvas exists
///          so every widget shares one implementation instead of repeating it.
///          makeRect()/makeText() build (but do not onInit()) renderables sized from a
///          pixel-space Rect - the caller (a widget's onAttach()) still owns calling
///          onInit()/onDestroy() on the result, same contract as any other
///          Aello::IRenderable.
class Canvas {
private:
    uint32_t mWindowWidth = 0;
    uint32_t mWindowHeight = 0;

    PipelineDesc mSolidPipelineDesc;
    std::shared_ptr<IPipeline> mSolidPipeline;

    PipelineDesc mTextPipelineDesc;
    std::shared_ptr<IPipeline> mTextPipeline;

    /// @brief The glyph atlas texture bound into mTextPipeline's "glyphAtlas" slot - see
    ///        init()'s own doc comment on why there is exactly one, for the whole Canvas
    std::unique_ptr<ITexture> mGlyphAtlasTexture;

public:
    /// @brief Load Aello_GUI's bundled chrome shaders, create this canvas's pipelines,
    ///        and bind `defaultFont`'s glyph atlas into the shared text pipeline
    /// @details Shaders are loaded from "shaders/aello_gui_*.spv" - the fixed output path
    ///          aello_gui_add_shaders() (see submodules/Aello_GUI/CMakeFiles/shaders.cmake)
    ///          compiles Aello_GUI's bundled shaders/ sources to in a consuming app's own
    ///          build output, alongside the app's own compiled shaders.
    ///
    ///          `defaultFont` exists because of a hard constraint, not a design choice:
    ///          Aello::IFontAsset::instantiate() binds a font's glyph atlas into ONE
    ///          pipeline's single set=1 descriptor slot (see its own doc comment, and
    ///          Aello_Example's PreviewPanelLayer/AudioDemoLayer, which each sidestep this
    ///          by giving every distinct font its own separate pipeline). Since every
    ///          Aello_GUI widget shares this one Canvas's one text pipeline, they
    ///          currently all render with whichever single font was instantiated here -
    ///          every widget in a given GUILayer must use the same Aello::IFontAsset.
    ///          Supporting more than one simultaneously-visible font would mean a text
    ///          pipeline per distinct font, which is a real future extension, not
    ///          something this first pass needs.
    /// @param renderer The renderer to create pipelines against
    /// @param windowWidth The main window's width, in pixels - used only for pixel<->NDC
    ///                     conversion
    /// @param windowHeight The main window's height, in pixels
    /// @param defaultFont The font every widget drawn through this canvas renders text
    ///                     with - must outlive this canvas
    void init(IRenderer& renderer, uint32_t windowWidth, uint32_t windowHeight, const IFontAsset& defaultFont);

    /// @brief Convert a pixel-space point to Vulkan NDC (+X right, +Y down)
    /// @details Used for any pixel-space position - a quad's center (makeRect()) as much
    ///          as a text baseline's origin (makeText()); the conversion itself doesn't
    ///          care what the point represents.
    /// @param pointPx The point, in pixels, relative to the window's top-left corner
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

    /// @brief Build (but do not onInit()) screen-space text anchored at a pixel-space
    ///        baseline origin
    /// @param font The font to sample glyphs from - must outlive the returned RText
    /// @param text The string to render
    /// @param baselineOriginPx The text's baseline start, in pixel space (see RText's
    ///                         own doc comment on baseline anchoring)
    /// @return The built text, drawn with getTextPipeline() - bind it, set its "tint"
    ///         push constant, then call its onRender()
    std::unique_ptr<RText> makeText(const IFontAsset& font, std::string_view text,
                                    const glm::vec2& baselineOriginPx) const;

    /// @brief Measure a string's rendered width, in pixels, at its rasterized size
    /// @details Aello::IFontAsset exposes per-glyph advance (see Aello::GlyphInfo) but no
    ///          whole-string measurement of its own - needed here to center a label
    ///          within a Button/Window title bar. Characters outside the font's
    ///          rasterized range are silently skipped, same as Aello::RText itself.
    /// @param font The font `text` would be rendered with
    /// @param text The string to measure
    /// @return The string's total advance width, in pixels
    static float measureTextWidth(const IFontAsset& font, std::string_view text);

    /// @brief Get the shared pipeline solid-colored widget chrome (panel/window
    ///        backgrounds, borders, sliders' tracks, etc.) draws with
    /// @return The solid-color pipeline
    IPipeline& getSolidPipeline() const {
        return *mSolidPipeline;
    }

    /// @brief Get the shared pipeline widget labels/text input draw with
    /// @return The text pipeline
    IPipeline& getTextPipeline() const {
        return *mTextPipeline;
    }
};

} // namespace Aello::GUI
