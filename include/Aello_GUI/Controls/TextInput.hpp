/**
 * @file TextInput.hpp
 * @author Shodan
 * @brief A single-line, click-to-focus editable text field with a blinking caret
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

#include <functional>
#include <memory>
#include <string>

namespace Aello::GUI {

class Canvas;

/// @brief A single-line editable text field with a blinking caret.
/// @ingroup cpp_api
class TextInput : public IWidget {
private:
    std::shared_ptr<IFontAsset> mFont;
    std::string mText;
    std::size_t mCursorIndex = 0;

    bool mFocused = false;
    float mCaretBlinkTimerSec = 0.0f;
    bool mCaretVisible = true;

    glm::vec4 mBackgroundColor{0.08f, 0.08f, 0.1f, 1.0f};
    glm::vec4 mFocusedBackgroundColor{0.14f, 0.14f, 0.18f, 1.0f};
    glm::vec4 mTextColor{1.0f, 1.0f, 1.0f, 1.0f};
    glm::vec4 mCaretColor{1.0f, 1.0f, 1.0f, 1.0f};

    std::unique_ptr<RScreenQuad> mBackgroundQuad;
    std::unique_ptr<RText> mTextRenderable;
    std::unique_ptr<RScreenQuad> mCaretQuad;

    Canvas* mCanvas = nullptr;
    IRenderer* mRenderer = nullptr;

    std::function<void(const std::string&)> mOnSubmit;
    std::function<void(const std::string&)> mOnChange;
    std::function<void()> mOnBlur;

    void rebuildBackground();

    void rebuildText();

    void rebuildCaret();

    void resetCaretBlink();

    std::size_t computeCursorIndexForX(float relativeXPx) const;

public:
    /// @brief Construct a text input.
    /// @param font The font to render with; must outlive this text input
    /// @param initialText The field's starting content
    TextInput(std::shared_ptr<IFontAsset> font, std::string initialText = "");

    const std::string& getText() const;

    /// @brief Set the field content without invoking the change callback.
    void setText(const std::string& text);

    /// @brief Set the callback for Enter/KP_Enter.
    void setOnSubmit(std::function<void(const std::string&)> callback);

    /// @brief Set the callback for any text change.
    void setOnChange(std::function<void(const std::string&)> callback);

    /// @brief Set the callback for losing keyboard focus.
    void setOnBlur(std::function<void()> callback);

    glm::vec2 getMinSize() const override;

    bool acceptsFocus() const override;

    void onFocusGained() override;
    void onFocusLost() override;

    void setRect(const Rect& rect) override;

    void onAttach(Canvas& canvas, IRenderer& renderer) override;

    void onDetach(IRenderer& renderer) override;

    void onUpdate(float deltaTime) override;

    void onPaint(Canvas& canvas, IRenderer& renderer) override;

    bool onMouseButton(const glm::vec2& pointPx, const MouseButtonEvent& event, IInputContext& input) override;

    /// @brief Edit the text from a key event
    /// @note A focused TextInput consumes every key. No layer below the GUI gets it.
    /// @param event The key event
    /// @return Always true while the field has focus
    bool onKeyboard(const KeyboardEvent& event) override;

    bool onChar(const CharEvent& event) override;
};

} // namespace Aello::GUI
