/**
 * @file Label.hpp
 * @author Shodan
 * @brief A plain, non-interactive text widget
 * @version 0.1
 * @date 2026-08-06
 *
 * @copyright Copyright (c) 2026
 *
 */

#pragma once

#include "Aello_GUI/Core/IWidget.hpp"

#include <Aello/Renderer/Renderables/TextRenderable.hpp>
#include <Aello/Resource/IFontAsset.hpp>

#include <glm/glm.hpp>

#include <memory>
#include <string>

namespace Aello::GUI {

class Canvas;

/// @brief A single line of static text, left-aligned within its rect
/// @details getMinSize() is content-driven (measures the string at attach-construction
///          time via Canvas::measureTextWidth()) rather than the IWidget base's "whatever
///          getRect() currently is" default - this is the widget the base class's own
///          doc comment on getMinSize() anticipated overriding it.
/// @ingroup cpp_api
class Label : public IWidget {
private:
    std::shared_ptr<IFontAsset> mFont;
    std::string mText;
    glm::vec4 mColor;

    std::unique_ptr<RText> mTextRenderable;

    /// @brief Captured in onAttach() - needed by setRect() to rebuild mTextRenderable
    ///        if this label is moved after it's already attached (see Window::translate())
    Canvas* mCanvas = nullptr;
    IRenderer* mRenderer = nullptr;

    /// @brief (Re)build mTextRenderable at this label's current rect - shared by
    ///        onAttach() and setRect()
    void rebuildText();

    /// @brief Truncate `text`, appending an ellipsis, so it fits within `maxWidthPx` -
    ///        returns `text` unchanged if it already fits, or if `maxWidthPx` isn't a
    ///        real constraint (<= 0)
    /// @details getMinSize() stays content-driven regardless (a sizer without a stretch
    ///          factor still gets the label its full natural width) - this only affects
    ///          what's actually drawn once a sizer has squeezed this label's rect
    ///          narrower than that, so long text no longer overshoots into whatever's
    ///          beside/after it.
    std::string truncateToFit(const std::string& text, float maxWidthPx) const;

public:
    /// @brief Construct a label
    /// @param font The font to render with - must outlive this label
    /// @param text The text to display
    /// @param color The text's tint color (RGBA)
    Label(std::shared_ptr<IFontAsset> font, std::string text, const glm::vec4& color = glm::vec4(1.0f));

    /// @brief Get the displayed text
    /// @return The text
    const std::string& getText() const;

    /// @brief Replace the displayed text, rebuilding it in place at this label's
    ///        current rect
    /// @details No-op if `text` equals the current string (same cheap-check
    ///          Aello::RText::setText() itself already does) - safe to call every frame
    ///          with a recomputed value. Otherwise destroys and rebuilds every glyph
    ///          quad - a GPU-idle-blocking call per glyph (see Aello::RText::setText()'s
    ///          own doc comment) - so still meant for text that changes on a human/UI
    ///          cadence, not continuously. Does NOT change this label's rect or notify
    ///          its parent's sizer, so a caller relying on fixed line positions (e.g. a
    ///          pool of pre-laid-out log lines) can update text freely without
    ///          re-triggering layout.
    /// @param text The new text to display
    void setText(std::string text);

    /// @brief Change this label's tint color
    /// @details Cheap - just a stored value applied at the next onPaint(), no rebuild.
    /// @param color The new tint color (RGBA)
    void setColor(const glm::vec4& color);

    /// @brief Get this label's current tint color
    /// @return The tint color (RGBA)
    const glm::vec4& getColor() const;

    glm::vec2 getMinSize() const override;

    /// @brief Reposition this label, rebuilding its text if already attached
    void setRect(const Rect& rect) override;

    /// @brief Build this label's text at its current rect's top-left corner
    void onAttach(Canvas& canvas, IRenderer& renderer) override;

    /// @brief Destroy this label's text
    void onDetach(IRenderer& renderer) override;

    /// @brief Draw this label's text
    void onPaint(Canvas& canvas, IRenderer& renderer) override;
};

} // namespace Aello::GUI
