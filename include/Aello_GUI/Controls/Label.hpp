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

public:
    /// @brief Construct a label
    /// @param font The font to render with - must outlive this label
    /// @param text The text to display
    /// @param color The text's tint color (RGBA)
    Label(std::shared_ptr<IFontAsset> font, std::string text, const glm::vec4& color = glm::vec4(1.0f));

    /// @brief Get the displayed text
    /// @return The text
    const std::string& getText() const {
        return mText;
    }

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
