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

/// @brief A single-line editable text field
/// @details Click to focus (via IInputContext::requestFocus()) and place the caret at
///          the clicked position; while focused, typed characters (Aello::CharEvent)
///          insert at the caret, and Backspace/Delete/Left/Right/Home/End/Enter
///          (Aello::KeyboardEvent) edit/move/submit. Only codepoints in
///          Aello::IFontAsset's rasterized range (ASCII 32-126) are accepted - anything
///          else is silently ignored, same as Aello::RText itself.
///
///          No text selection (shift+arrow, drag-select) in this first version - just a
///          single caret position. Rebuilding the displayed text on every keystroke
///          (destroy+recreate every glyph quad, see Aello::RText::setText()'s own doc
///          comment) is fine here unlike Window's drag: a keystroke is a discrete,
///          human-paced event, not a continuous per-frame one, which is exactly the
///          "changes on user action" case that same doc comment says is fine.
class TextInput : public IWidget {
private:
    std::shared_ptr<IFontAsset> mFont;
    std::string mText;
    std::size_t mCursorIndex = 0; ///< Index into mText (byte index - ASCII-only content)

    bool mFocused = false;
    float mCaretBlinkTimerSec = 0.0f;
    bool mCaretVisible = true;

    glm::vec4 mBackgroundColor{0.08f, 0.08f, 0.1f, 1.0f};
    glm::vec4 mFocusedBackgroundColor{0.14f, 0.14f, 0.18f, 1.0f};
    glm::vec4 mTextColor{1.0f, 1.0f, 1.0f, 1.0f};
    glm::vec4 mCaretColor{1.0f, 1.0f, 1.0f, 1.0f};

    std::unique_ptr<RScreenQuad> mBackgroundQuad;
    std::unique_ptr<RText> mTextRenderable; ///< Null while mText is empty
    std::unique_ptr<RScreenQuad> mCaretQuad;

    Canvas* mCanvas = nullptr;
    IRenderer* mRenderer = nullptr;

    std::function<void(const std::string&)> mOnSubmit; ///< Enter/KP_Enter
    std::function<void(const std::string&)> mOnChange; ///< Any edit
    std::function<void()> mOnBlur;                     ///< Focus lost

    /// @brief Rebuild the background quad at this field's current rect
    void rebuildBackground();

    /// @brief Rebuild mTextRenderable from mText - destroys it and leaves it null if
    ///        mText is empty
    void rebuildText();

    /// @brief Rebuild the caret quad at mCursorIndex's current pixel offset
    void rebuildCaret();

    /// @brief Reset the caret to visible and restart its blink timer - call after any
    ///        edit/move so the caret doesn't disappear mid-edit
    void resetCaretBlink();

    /// @brief Find the character index closest to a click's pixel offset from this
    ///        field's left edge (used for click-to-position)
    std::size_t computeCursorIndexForX(float relativeXPx) const;

public:
    /// @brief Construct a text input
    /// @param font The font to render with - must outlive this text input
    /// @param initialText The field's starting content
    TextInput(std::shared_ptr<IFontAsset> font, std::string initialText = "");

    /// @brief Get the field's current content
    /// @return The current text
    const std::string& getText() const {
        return mText;
    }

    /// @brief Set the field's content programmatically (does not invoke onChange -
    ///        mirrors Checkbox::setChecked()'s own "direct set doesn't fire the
    ///        callback" convention), moving the caret to the end
    /// @param text The new content
    void setText(const std::string& text);

    /// @brief Set the callback invoked when Enter/KP_Enter is pressed while focused
    /// @param callback The callback to invoke, given the current text
    void setOnSubmit(std::function<void(const std::string&)> callback) {
        mOnSubmit = std::move(callback);
    }

    /// @brief Set the callback invoked whenever the text changes (typing, backspace/delete)
    /// @param callback The callback to invoke, given the new text
    void setOnChange(std::function<void(const std::string&)> callback) {
        mOnChange = std::move(callback);
    }

    /// @brief Set the callback invoked when this field loses keyboard focus
    /// @param callback The callback to invoke
    void setOnBlur(std::function<void()> callback) {
        mOnBlur = std::move(callback);
    }

    glm::vec2 getMinSize() const override;

    bool acceptsFocus() const override {
        return true;
    }

    void onFocusGained() override;
    void onFocusLost() override;

    /// @brief Reposition this field, rebuilding its background/text/caret if already attached
    void setRect(const Rect& rect) override;

    /// @brief Build this field's background, text (if any), and caret at its current rect
    void onAttach(Canvas& canvas, IRenderer& renderer) override;

    /// @brief Destroy this field's background/text/caret
    void onDetach(IRenderer& renderer) override;

    /// @brief Advance the caret blink timer while focused
    void onUpdate(float deltaTime) override;

    /// @brief Draw the background, text (if any), and caret (if focused and currently visible)
    void onPaint(Canvas& canvas, IRenderer& renderer) override;

    /// @brief Click to focus and place the caret at the clicked position
    bool onMouseButton(const glm::vec2& pointPx, const MouseButtonEvent& event, IInputContext& input) override;

    /// @brief Edit/move/submit - always consumes while focused (see this class's own
    ///        doc comment on why nothing should fall through to a layer beneath while
    ///        typing, even for a key this field doesn't specifically act on)
    bool onKeyboard(const KeyboardEvent& event) override;

    /// @brief Insert a typed character at the caret
    bool onChar(const CharEvent& event) override;
};

} // namespace Aello::GUI
