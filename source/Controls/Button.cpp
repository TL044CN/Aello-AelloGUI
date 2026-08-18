/**
 * @file Button.cpp
 * @author Shodan
 * @brief Implementation of Button
 * @version 0.1
 * @date 2026-08-06
 *
 * @copyright Copyright (c) 2026
 *
 */

#include "Aello_GUI/Controls/Button.hpp"
#include "Aello_GUI/Core/Canvas.hpp"

#include <Aello/Renderer/IPipeline.hpp>
#include <Aello/Renderer/IRenderer.hpp>

#include <GLFW/glfw3.h>

namespace Aello::GUI {

Button::Button(std::shared_ptr<IFontAsset> font, std::string label, const glm::vec4& normalColor,
               const glm::vec4& hoverColor, const glm::vec4& pressedColor, const glm::vec4& textColor)
    : mFont(std::move(font)), mLabel(std::move(label)), mNormalColor(normalColor), mHoverColor(hoverColor),
      mPressedColor(pressedColor), mTextColor(textColor) {}

void Button::setOnClick(std::function<void()> callback) {
    mOnClick = std::move(callback);
}

glm::vec2 Button::getMinSize() const {
    constexpr float kHorizontalPaddingPx = 16.0f;
    constexpr float kVerticalPaddingPx = 10.0f;
    float textWidth = Canvas::measureTextWidth(*mFont, mLabel);
    return glm::vec2(textWidth + 2.0f * kHorizontalPaddingPx,
                     static_cast<float>(mFont->getPixelHeight()) + 2.0f * kVerticalPaddingPx);
}

void Button::rebuild() {
    if (not mCanvas || not mRenderer) return;

    if (mBackgroundQuad) mBackgroundQuad->onDestroy(*mRenderer);
    mBackgroundQuad = mCanvas->makeRect(mRect);
    mBackgroundQuad->onInit(*mRenderer);

    // Centered horizontally by the label's measured width; vertically
    // approximated from the font's ascender alone (no descender is exposed by
    // Aello::IFontAsset) - close enough for a single-line button label.
    if (mLabelText) mLabelText->onDestroy(*mRenderer);
    float textWidth = Canvas::measureTextWidth(*mFont, mLabel);
    glm::vec2 baselineOrigin(mRect.position.x + (mRect.size.x - textWidth) * 0.5f,
                             mRect.position.y + (mRect.size.y + mFont->getAscenderPx()) * 0.5f);
    mLabelText = mCanvas->makeText(*mFont, mLabel, baselineOrigin);
    mLabelText->onInit(*mRenderer);
}

void Button::setRect(const Rect& rect) {
    IWidget::setRect(rect);
    rebuild();
}

void Button::setLabel(std::string label) {
    if (label == mLabel) return;
    mLabel = std::move(label);
    rebuild();
}

void Button::onAttach(Canvas& canvas, IRenderer& renderer) {
    mCanvas = &canvas;
    mRenderer = &renderer;
    rebuild();
    IWidget::onAttach(canvas, renderer);
}

void Button::onDetach(IRenderer& renderer) {
    if (mLabelText) {
        mLabelText->onDestroy(renderer);
        mLabelText.reset();
    }
    if (mBackgroundQuad) {
        mBackgroundQuad->onDestroy(renderer);
        mBackgroundQuad.reset();
    }
    mCanvas = nullptr;
    mRenderer = nullptr;
    IWidget::onDetach(renderer);
}

void Button::onPaint(Canvas& canvas, IRenderer& renderer) {
    if (not isVisible()) return;

    glm::vec4 color = mPressed ? mPressedColor : (mHovered ? mHoverColor : mNormalColor);

    auto& solidPipeline = canvas.getSolidPipeline();
    solidPipeline.bind(renderer);
    solidPipeline.setPushConstant<glm::vec4>("color", color);
    solidPipeline.pushConstants();
    mBackgroundQuad->onRender(solidPipeline);
    solidPipeline.unbind(renderer);

    auto& textPipeline = canvas.getTextPipeline();
    textPipeline.bind(renderer);
    textPipeline.setPushConstant<glm::vec4>("tint", mTextColor);
    textPipeline.pushConstants();
    mLabelText->onRender(textPipeline);
    textPipeline.unbind(renderer);

    IWidget::onPaint(canvas, renderer);
}

bool Button::onCursorMove(const glm::vec2& pointPx, const CursorEvent& event, IInputContext& input) {
    if (not isVisible() || not isEnabled()) {
        mHovered = false;
        return false;
    }
    mHovered = hitTest(pointPx);
    return false;
}

bool Button::onMouseButton(const glm::vec2& pointPx, const MouseButtonEvent& event, IInputContext& input) {
    if (not isVisible() || not isEnabled()) return false;
    if (event.getButton() != GLFW_MOUSE_BUTTON_LEFT) return false;

    if (event.getAction() == GLFW_PRESS) {
        if (not hitTest(pointPx)) return false;
        mPressed = true;
        input.captureMouse(this);
        return true;
    }

    if (event.getAction() == GLFW_RELEASE) {
        if (not mPressed) return false;
        mPressed = false;
        input.releaseMouse();

        bool wasInside = hitTest(pointPx);
        mHovered = wasInside;
        if (wasInside && mOnClick) mOnClick();
        return true;
    }

    return false;
}

} // namespace Aello::GUI
