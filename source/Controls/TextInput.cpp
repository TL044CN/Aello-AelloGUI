/**
 * @file TextInput.cpp
 * @author Shodan
 * @brief Implementation of TextInput
 * @version 0.1
 * @date 2026-08-06
 *
 * @copyright Copyright (c) 2026
 *
 */

#include "Aello_GUI/Controls/TextInput.hpp"
#include "Aello_GUI/Core/Canvas.hpp"

#include <Aello/Renderer/IPipeline.hpp>
#include <Aello/Renderer/IRenderer.hpp>

#include <GLFW/glfw3.h>

namespace Aello::GUI {

namespace {
constexpr float kTextPaddingPx = 4.0f;
constexpr float kCaretWidthPx = 2.0f;
constexpr float kCaretVerticalMarginPx = 4.0f;
constexpr float kCaretBlinkIntervalSec = 0.5f;
} // namespace

TextInput::TextInput(std::shared_ptr<IFontAsset> font, std::string initialText)
    : mFont(std::move(font)), mText(std::move(initialText)), mCursorIndex(mText.size()) {}

const std::string& TextInput::getText() const {
    return mText;
}

void TextInput::setOnSubmit(std::function<void(const std::string&)> callback) {
    mOnSubmit = std::move(callback);
}

void TextInput::setOnChange(std::function<void(const std::string&)> callback) {
    mOnChange = std::move(callback);
}

void TextInput::setOnBlur(std::function<void()> callback) {
    mOnBlur = std::move(callback);
}

bool TextInput::acceptsFocus() const {
    return true;
}

glm::vec2 TextInput::getMinSize() const {
    return glm::vec2(150.0f, static_cast<float>(mFont->getPixelHeight()) + 12.0f);
}

void TextInput::rebuildText() {
    if (not mCanvas || not mRenderer) return;

    if (mTextRenderable) {
        mTextRenderable->onDestroy(*mRenderer);
        mTextRenderable.reset();
    }
    if (mText.empty()) return;

    glm::vec2 baselineOrigin(mRect.position.x + kTextPaddingPx,
                             mRect.position.y + (mRect.size.y + mFont->getAscenderPx()) * 0.5f);
    mTextRenderable = mCanvas->makeText(*mFont, mText, baselineOrigin);
    mTextRenderable->onInit(*mRenderer);
}

void TextInput::rebuildCaret() {
    if (not mCanvas || not mRenderer) return;

    if (mCaretQuad) {
        mCaretQuad->onDestroy(*mRenderer);
        mCaretQuad.reset();
    }

    float cursorOffsetPx = Canvas::measureTextWidth(*mFont, std::string_view(mText).substr(0, mCursorIndex));

    Rect caretRect;
    caretRect.position =
        glm::vec2(mRect.position.x + kTextPaddingPx + cursorOffsetPx, mRect.position.y + kCaretVerticalMarginPx);
    caretRect.size = glm::vec2(kCaretWidthPx, mRect.size.y - 2.0f * kCaretVerticalMarginPx);
    mCaretQuad = mCanvas->makeRect(caretRect);
    mCaretQuad->onInit(*mRenderer);
}

void TextInput::resetCaretBlink() {
    mCaretVisible = true;
    mCaretBlinkTimerSec = 0.0f;
}

std::size_t TextInput::computeCursorIndexForX(float relativeXPx) const {
    float targetX = relativeXPx - kTextPaddingPx;
    float accumulated = 0.0f;
    for (std::size_t i = 0; i < mText.size(); ++i) {
        std::optional<GlyphInfo> glyph = mFont->findGlyph(mText[i]);
        float advance = glyph ? glyph->advancePx : 0.0f;
        if (targetX < accumulated + advance * 0.5f) return i;
        accumulated += advance;
    }
    return mText.size();
}

void TextInput::setText(const std::string& text) {
    mText = text;
    mCursorIndex = mText.size();
    rebuildText();
    rebuildCaret();
}

void TextInput::onFocusGained() {
    mFocused = true;
    resetCaretBlink();
}

void TextInput::onFocusLost() {
    mFocused = false;
    if (mOnBlur) mOnBlur();
}

void TextInput::rebuildBackground() {
    if (not mCanvas || not mRenderer) return;

    if (mBackgroundQuad) mBackgroundQuad->onDestroy(*mRenderer);
    mBackgroundQuad = mCanvas->makeRect(mRect);
    mBackgroundQuad->onInit(*mRenderer);
}

void TextInput::setRect(const Rect& rect) {
    IWidget::setRect(rect);
    rebuildBackground();
    rebuildText();
    rebuildCaret();
}

void TextInput::onAttach(Canvas& canvas, IRenderer& renderer) {
    mCanvas = &canvas;
    mRenderer = &renderer;

    rebuildBackground();
    rebuildText();
    rebuildCaret();

    IWidget::onAttach(canvas, renderer);
}

void TextInput::onDetach(IRenderer& renderer) {
    if (mCaretQuad) {
        mCaretQuad->onDestroy(renderer);
        mCaretQuad.reset();
    }
    if (mTextRenderable) {
        mTextRenderable->onDestroy(renderer);
        mTextRenderable.reset();
    }
    if (mBackgroundQuad) {
        mBackgroundQuad->onDestroy(renderer);
        mBackgroundQuad.reset();
    }
    mCanvas = nullptr;
    mRenderer = nullptr;
    IWidget::onDetach(renderer);
}

void TextInput::onUpdate(float deltaTime) {
    if (mFocused) {
        mCaretBlinkTimerSec += deltaTime;
        if (mCaretBlinkTimerSec >= kCaretBlinkIntervalSec) {
            mCaretBlinkTimerSec -= kCaretBlinkIntervalSec;
            mCaretVisible = not mCaretVisible;
        }
    }
    IWidget::onUpdate(deltaTime);
}

void TextInput::onPaint(Canvas& canvas, IRenderer& renderer) {
    if (not isVisible()) return;

    auto& solidPipeline = canvas.getSolidPipeline();
    solidPipeline.bind(renderer);
    solidPipeline.setPushConstant<glm::vec4>("color", mFocused ? mFocusedBackgroundColor : mBackgroundColor);
    solidPipeline.pushConstants();
    mBackgroundQuad->onRender(solidPipeline);

    if (mFocused && mCaretVisible && mCaretQuad) {
        solidPipeline.setPushConstant<glm::vec4>("color", mCaretColor);
        solidPipeline.pushConstants();
        mCaretQuad->onRender(solidPipeline);
    }
    solidPipeline.unbind(renderer);

    if (mTextRenderable) {
        auto& textPipeline = canvas.getTextPipeline();
        textPipeline.bind(renderer);
        textPipeline.setPushConstant<glm::vec4>("tint", mTextColor);
        textPipeline.pushConstants();
        mTextRenderable->onRender(textPipeline);
        textPipeline.unbind(renderer);
    }

    IWidget::onPaint(canvas, renderer);
}

bool TextInput::onMouseButton(const glm::vec2& pointPx, const MouseButtonEvent& event, IInputContext& input) {
    if (not isVisible() || not isEnabled()) return false;
    if (event.getButton() != GLFW_MOUSE_BUTTON_LEFT || event.getAction() != GLFW_PRESS) return false;
    if (not hitTest(pointPx)) return false;

    input.requestFocus(this);
    mCursorIndex = computeCursorIndexForX(pointPx.x - mRect.position.x);
    rebuildCaret();
    resetCaretBlink();
    return true;
}

bool TextInput::onKeyboard(const KeyboardEvent& event) {
    if (event.getAction() != GLFW_PRESS && event.getAction() != GLFW_REPEAT) return true;

    switch (event.getKey()) {
    case GLFW_KEY_BACKSPACE:
        if (mCursorIndex > 0) {
            mText.erase(mCursorIndex - 1, 1);
            --mCursorIndex;
            rebuildText();
            rebuildCaret();
            resetCaretBlink();
            if (mOnChange) mOnChange(mText);
        }
        return true;
    case GLFW_KEY_DELETE:
        if (mCursorIndex < mText.size()) {
            mText.erase(mCursorIndex, 1);
            rebuildText();
            rebuildCaret();
            resetCaretBlink();
            if (mOnChange) mOnChange(mText);
        }
        return true;
    case GLFW_KEY_LEFT:
        if (mCursorIndex > 0) {
            --mCursorIndex;
            rebuildCaret();
            resetCaretBlink();
        }
        return true;
    case GLFW_KEY_RIGHT:
        if (mCursorIndex < mText.size()) {
            ++mCursorIndex;
            rebuildCaret();
            resetCaretBlink();
        }
        return true;
    case GLFW_KEY_HOME:
        mCursorIndex = 0;
        rebuildCaret();
        resetCaretBlink();
        return true;
    case GLFW_KEY_END:
        mCursorIndex = mText.size();
        rebuildCaret();
        resetCaretBlink();
        return true;
    case GLFW_KEY_ENTER:
    case GLFW_KEY_KP_ENTER:
        if (mOnSubmit) mOnSubmit(mText);
        return true;
    default:
        // Still consumed - a focused text field swallows every key so nothing beneath
        // the GUI layer (e.g. a camera controller bound to WASD) reacts while typing.
        return true;
    }
}

bool TextInput::onChar(const CharEvent& event) {
    unsigned int codepoint = event.getCodepoint();
    if (codepoint < 32 || codepoint > 126) return true;

    mText.insert(mText.begin() + static_cast<std::ptrdiff_t>(mCursorIndex), static_cast<char>(codepoint));
    ++mCursorIndex;
    rebuildText();
    rebuildCaret();
    resetCaretBlink();
    if (mOnChange) mOnChange(mText);
    return true;
}

} // namespace Aello::GUI
