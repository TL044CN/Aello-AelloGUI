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

/// @brief A push button: a solid background quad (tinted by hover/pressed
/// state) with a
///        centered text label
/// @details Uses IInputContext::captureMouse() on press so a fast drag off the
/// button
///          before releasing is tracked correctly (see onMouseButton()) - the
///          click only commits if the release lands back inside the button,
///          standard push-button behavior.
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

    /// @brief Captured in onAttach() - needed by setRect() to rebuild this
    /// button's
    ///        quad/label if moved after it's already attached (see
    ///        Window::translate())
    Canvas* mCanvas = nullptr;
    IRenderer* mRenderer = nullptr;

    /// @brief (Re)build the background quad and label text at this button's
    /// current
    ///        rect - shared by onAttach() and setRect()
    void rebuild();

public:
    /// @brief Construct a button
    /// @param font The font to render the label with - must outlive this button
    /// @param label The button's text label
    /// @param normalColor The background color when idle
    /// @param hoverColor The background color while hovered
    /// @param pressedColor The background color while pressed
    /// @param textColor The label's tint color
    Button(std::shared_ptr<IFontAsset> font, std::string label,
           const glm::vec4& normalColor = glm::vec4(0.25f, 0.25f, 0.3f, 1.0f),
           const glm::vec4& hoverColor = glm::vec4(0.32f, 0.32f, 0.4f, 1.0f),
           const glm::vec4& pressedColor = glm::vec4(0.18f, 0.18f, 0.22f, 1.0f),
           const glm::vec4& textColor = glm::vec4(1.0f));

    /// @brief Set the callback invoked when this button is clicked (pressed, then
    ///        released with the cursor still inside its bounds)
    /// @param callback The callback to invoke
    void setOnClick(std::function<void()> callback) {
        mOnClick = std::move(callback);
    }

    /// @brief Change this button's label text, rebuilding it if already attached
    /// @details No-op if `label` is unchanged - safe to call every frame with a
    ///          recomputed value (e.g. a toggle button whose text tracks external
    ///          state)
    /// @param label The new label text
    void setLabel(std::string label);

    glm::vec2 getMinSize() const override;

    /// @brief Reposition this button, rebuilding its quad/label if already
    /// attached
    void setRect(const Rect& rect) override;

    /// @brief Build this button's background quad and label text at its current
    /// rect
    void onAttach(Canvas& canvas, IRenderer& renderer) override;

    /// @brief Destroy this button's background quad and label text
    void onDetach(IRenderer& renderer) override;

    /// @brief Draw this button's background (tinted by hover/pressed state) and
    /// label
    void onPaint(Canvas& canvas, IRenderer& renderer) override;

    /// @brief Track whether the cursor is currently hovering this button
    bool onCursorMove(const glm::vec2& pointPx, const CursorEvent& event, IInputContext& input) override;

    /// @brief Press-and-capture on press; commit the click on release only if
    /// still inside
    bool onMouseButton(const glm::vec2& pointPx, const MouseButtonEvent& event, IInputContext& input) override;
};

} // namespace Aello::GUI
