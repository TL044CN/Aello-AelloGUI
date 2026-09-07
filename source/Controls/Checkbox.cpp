/**
 * @file Checkbox.cpp
 * @author Shodan
 * @brief Implementation of Checkbox
 * @version 0.1
 * @date 2026-08-06
 *
 * @copyright Copyright (c) 2026
 *
 */

#include "Aello_GUI/Controls/Checkbox.hpp"
#include "Aello_GUI/Core/Canvas.hpp"

#include <Aello/Renderer/IPipeline.hpp>
#include <Aello/Renderer/IRenderer.hpp>

#include <GLFW/glfw3.h>

#include <algorithm>

#include <Aello/Renderer/Scene/DrawCommand.hpp>

namespace Aello::GUI {

Checkbox::Checkbox(std::shared_ptr<IFontAsset> font, std::string label, bool checked)
    : mFont(std::move(font)), mLabel(std::move(label)), mChecked(checked), mBoxColor(0.25f, 0.25f, 0.3f, 1.0f),
      mHoverColor(0.32f, 0.32f, 0.4f, 1.0f), mCheckColor(0.5f, 0.75f, 0.5f, 1.0f), mTextColor(1.0f) {}

bool Checkbox::isChecked() const {
    return mChecked;
}

void Checkbox::setChecked(bool checked) {
    mChecked = checked;
}

void Checkbox::setOnToggle(std::function<void(bool)> callback) {
    mOnToggle = std::move(callback);
}

glm::vec2 Checkbox::getMinSize() const {
    float width = kBoxSizePx + kLabelGapPx + Canvas::measureTextWidth(*mFont, mLabel);
    float height = std::max(kBoxSizePx, static_cast<float>(mFont->getPixelHeight()));
    return glm::vec2(width, height);
}

void Checkbox::rebuild() {
    if (not mCanvas || not mRenderer) return;

    Rect boxRect;
    boxRect.position = mRect.position + glm::vec2(0.0f, (mRect.size.y - kBoxSizePx) * 0.5f);
    boxRect.size = glm::vec2(kBoxSizePx, kBoxSizePx);
    if (mBoxQuad) mBoxQuad->onDestroy(*mRenderer);
    mBoxQuad = mCanvas->makeRect(boxRect);
    mBoxQuad->onInit(*mRenderer);

    constexpr float kCheckInsetPx = 4.0f;
    Rect checkRect;
    checkRect.position = boxRect.position + glm::vec2(kCheckInsetPx, kCheckInsetPx);
    checkRect.size = boxRect.size - glm::vec2(2.0f * kCheckInsetPx, 2.0f * kCheckInsetPx);
    if (mCheckQuad) mCheckQuad->onDestroy(*mRenderer);
    mCheckQuad = mCanvas->makeRect(checkRect);
    mCheckQuad->onInit(*mRenderer);

    if (mLabelText) mLabelText->onDestroy(*mRenderer);
    glm::vec2 baselineOrigin(mRect.position.x + kBoxSizePx + kLabelGapPx,
                             mRect.position.y + (mRect.size.y + mFont->getAscenderPx()) * 0.5f);
    mLabelText = mCanvas->makeText(*mFont, mLabel, baselineOrigin);
    mLabelText->onInit(*mRenderer);
}

void Checkbox::setRect(const Rect& rect) {
    IWidget::setRect(rect);
    rebuild();
}

void Checkbox::onAttach(Canvas& canvas, IRenderer& renderer) {
    mCanvas = &canvas;
    mRenderer = &renderer;
    rebuild();
    IWidget::onAttach(canvas, renderer);
}

void Checkbox::onDetach(IRenderer& renderer) {
    if (mLabelText) {
        mLabelText->onDestroy(renderer);
        mLabelText.reset();
    }
    if (mCheckQuad) {
        mCheckQuad->onDestroy(renderer);
        mCheckQuad.reset();
    }
    if (mBoxQuad) {
        mBoxQuad->onDestroy(renderer);
        mBoxQuad.reset();
    }
    mCanvas = nullptr;
    mRenderer = nullptr;
    IWidget::onDetach(renderer);
}

void Checkbox::onPaint(Canvas& canvas, IRenderer& renderer) {
    if (not isVisible()) return;

    auto& solidPipeline = canvas.getSolidPipeline();
    solidPipeline.bind(renderer);
    solidPipeline.setPushConstant<glm::vec4>("color", mHovered ? mHoverColor : mBoxColor);
    solidPipeline.pushConstants();
    Aello::submitDrawCommands(solidPipeline, *mBoxQuad);
    if (mChecked) {
        solidPipeline.setPushConstant<glm::vec4>("color", mCheckColor);
        solidPipeline.pushConstants();
        Aello::submitDrawCommands(solidPipeline, *mCheckQuad);
    }
    solidPipeline.unbind(renderer);

    auto& textPipeline = canvas.getTextPipeline();
    textPipeline.bind(renderer);
    textPipeline.setPushConstant<glm::vec4>("tint", mTextColor);
    textPipeline.pushConstants();
    Aello::submitDrawCommands(textPipeline, *mLabelText);
    textPipeline.unbind(renderer);

    IWidget::onPaint(canvas, renderer);
}

bool Checkbox::onCursorMove(const glm::vec2& pointPx, const CursorEvent& event, IInputContext& input) {
    if (not isVisible() || not isEnabled()) {
        mHovered = false;
        return false;
    }
    mHovered = hitTest(pointPx);
    return false;
}

bool Checkbox::onMouseButton(const glm::vec2& pointPx, const MouseButtonEvent& event, IInputContext& input) {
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
        if (wasInside) {
            mChecked = not mChecked;
            if (mOnToggle) mOnToggle(mChecked);
        }
        return true;
    }

    return false;
}

} // namespace Aello::GUI
