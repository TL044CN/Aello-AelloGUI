/**
 * @file Button.hpp
 * @author Shodan
 * @brief A clickable, hover/press-aware push button with a centered label
 * @version 0.1
 * @date 2026-08-06
 *
 * @copyright Copyright (c) 2026
 *
 */

#pragma once

#include "Aello_GUI/Core/IWidget.hpp"

#include <Aello/Renderer/Renderables/ScreenQuadRenderable.hpp>
#include <Aello/Renderer/Renderables/TextRenderable.hpp>
#include <Aello/Resource/IFontAsset.hpp>

#include <glm/glm.hpp>

#include <functional>
#include <memory>
#include <string>

namespace Aello::GUI {

class Canvas;

/// @brief A clickable button with a label and hover/pressed states
/// @details Captures mouse on press and commits only if the release lands inside.
/// @ingroup cpp_api
class Button : public IWidget {
private:
    std::shared_ptr<IFontAsset> mFont;
    std::string mLabel;

    glm::vec4 mNormalColor;
    glm::vec4 mHoverColor;
    glm::vec4 mPressedColor;
    glm::vec4 mTextColor;

    std::unique_ptr<RScreenQuad> mBackgroundQuad;
    std::unique_ptr<RText> mLabelText;

    bool mHovered = false;
    bool mPressed = false;

    std::function<void()> mOnClick;

    Canvas* mCanvas = nullptr;      ///< Captured in onAttach(), used by setRect()
    IRenderer* mRenderer = nullptr; ///< Captured in onAttach(), used by setRect()

    void rebuild();

public:
    /// @brief Create a button with the given label and colors
    /// @param font The font to render the label. Must outlive this button.
    /// @param label The button label text
    /// @param normalColor Background color when idle
    /// @param hoverColor Background color while hovered
    /// @param pressedColor Background color while pressed
    /// @param textColor Label text color
    Button(std::shared_ptr<IFontAsset> font, std::string label,
           const glm::vec4& normalColor = glm::vec4(0.25f, 0.25f, 0.3f, 1.0f),
           const glm::vec4& hoverColor = glm::vec4(0.32f, 0.32f, 0.4f, 1.0f),
           const glm::vec4& pressedColor = glm::vec4(0.18f, 0.18f, 0.22f, 1.0f),
           const glm::vec4& textColor = glm::vec4(1.0f));

    /// @brief Set the click callback
    /// @param callback Called when pressed then released inside the button
    void setOnClick(std::function<void()> callback);

    /// @brief Change the label text
    /// @details Safe to call every frame with recomputed values. No-op if unchanged.
    /// @param label The new label text
    void setLabel(std::string label);

    glm::vec2 getMinSize() const override;

    /// @brief Rebuild the button geometry after resizing
    void setRect(const Rect& rect) override;

    /// @brief Build the button's background and label
    void onAttach(Canvas& canvas, IRenderer& renderer) override;

    /// @brief Destroy the button's background and label
    void onDetach(IRenderer& renderer) override;

    /// @brief Paint the button (tinted by hover/pressed state) and label
    void onPaint(Canvas& canvas, IRenderer& renderer) override;

    /// @brief Track hover state
    bool onCursorMove(const glm::vec2& pointPx, const CursorEvent& event, IInputContext& input) override;

    /// @brief Handle press and release
    bool onMouseButton(const glm::vec2& pointPx, const MouseButtonEvent& event, IInputContext& input) override;
};

} // namespace Aello::GUI
