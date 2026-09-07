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

/// @brief A line of static text, left-aligned within its rect.
/// @ingroup cpp_api
class Label : public IWidget {
private:
    std::shared_ptr<IFontAsset> mFont;
    std::string mText;
    glm::vec4 mColor;

    std::unique_ptr<RText> mTextRenderable;

    Canvas* mCanvas = nullptr;
    IRenderer* mRenderer = nullptr;

    void rebuildText();

    std::string truncateToFit(const std::string& text, float maxWidthPx) const;

public:
    /// @brief Construct a label
    /// @param font The font to render with - must outlive this label
    /// @param text The text to display
    /// @param color The text's tint color (RGBA)
    Label(std::shared_ptr<IFontAsset> font, std::string text, const glm::vec4& color = glm::vec4(1.0f));

    const std::string& getText() const;

    /// @brief Replace the displayed text.
    /// @details No-op unless text changes. Expensive; meant for human/UI-cadence changes.
    /// @param text The new text to display
    void setText(std::string text);

    /// @brief Change this label's tint color.
    void setColor(const glm::vec4& color);

    const glm::vec4& getColor() const;

    glm::vec2 getMinSize() const override;

    void setRect(const Rect& rect) override;

    void onAttach(Canvas& canvas, IRenderer& renderer) override;

    void onDetach(IRenderer& renderer) override;

    void onPaint(Canvas& canvas, IRenderer& renderer) override;
};

} // namespace Aello::GUI
