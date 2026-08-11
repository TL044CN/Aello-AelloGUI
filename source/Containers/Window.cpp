/**
 * @file Window.cpp
 * @author Shodan
 * @brief Implementation of Window
 * @version 0.1
 * @date 2026-08-06
 *
 * @copyright Copyright (c) 2026
 *
 */

#include "Aello_GUI/Containers/Window.hpp"
#include "Aello_GUI/Core/Canvas.hpp"

#include <Aello/Renderer/IPipeline.hpp>
#include <Aello/Renderer/IRenderer.hpp>

#include <GLFW/glfw3.h>

namespace Aello::GUI {

Window::Window(std::shared_ptr<IFontAsset> font, std::string title, const glm::vec4& backgroundColor)
    : Panel(backgroundColor), mFont(std::move(font)), mTitle(std::move(title)) {}

Rect Window::getTitleBarRect() const {
    return Rect{mRect.position, glm::vec2(mRect.size.x, kTitleBarHeightPx)};
}

Rect Window::getCloseButtonRect() const {
    glm::vec2 position(mRect.position.x + mRect.size.x - kTitleBarPaddingPx - kCloseButtonSizePx,
                       mRect.position.y + (kTitleBarHeightPx - kCloseButtonSizePx) * 0.5f);
    return Rect{position, glm::vec2(kCloseButtonSizePx, kCloseButtonSizePx)};
}

Rect Window::getContentRect() const {
    glm::vec2 offset(0.0f, kTitleBarHeightPx);
    return Rect{mRect.position + offset, mRect.size - offset};
}

void Window::rebuildQuads() {
    if (not mCanvas || not mRenderer) return;

    if (mTitleBarQuad) mTitleBarQuad->onDestroy(*mRenderer);
    mTitleBarQuad = mCanvas->makeRect(getTitleBarRect());
    mTitleBarQuad->onInit(*mRenderer);

    if (mCloseButtonQuad) mCloseButtonQuad->onDestroy(*mRenderer);
    mCloseButtonQuad = mCanvas->makeRect(getCloseButtonRect());
    mCloseButtonQuad->onInit(*mRenderer);
}

void Window::rebuildTitleText() {
    if (not mCanvas || not mRenderer) return;

    if (mTitleText) mTitleText->onDestroy(*mRenderer);
    glm::vec2 baselineOrigin(mRect.position.x + kTitleBarPaddingPx,
                             mRect.position.y + (kTitleBarHeightPx + mFont->getAscenderPx()) * 0.5f);
    mTitleText = mCanvas->makeText(*mFont, mTitle, baselineOrigin);
    mTitleText->onInit(*mRenderer);
}

void Window::setRect(const Rect& rect) {
    Panel::setRect(rect);
    rebuildQuads();
    if (not mDragging) rebuildTitleText();
}

void Window::onAttach(Canvas& canvas, IRenderer& renderer) {
    Panel::onAttach(canvas, renderer);
    rebuildQuads();
    rebuildTitleText();
}

void Window::onUpdate(float deltaTime) {
    if (mHasPendingDragMove) {
        translate(mPendingDragPosition - mRect.position);
        mHasPendingDragMove = false;
    }
    Panel::onUpdate(deltaTime);
}

void Window::onDetach(IRenderer& renderer) {
    if (mTitleText) {
        mTitleText->onDestroy(renderer);
        mTitleText.reset();
    }
    if (mCloseButtonQuad) {
        mCloseButtonQuad->onDestroy(renderer);
        mCloseButtonQuad.reset();
    }
    if (mTitleBarQuad) {
        mTitleBarQuad->onDestroy(renderer);
        mTitleBarQuad.reset();
    }
    Panel::onDetach(renderer);
}

void Window::onPaint(Canvas& canvas, IRenderer& renderer) {
    if (not isVisible()) return;

    Panel::onPaint(canvas, renderer);

    auto& solidPipeline = canvas.getSolidPipeline();
    solidPipeline.bind(renderer);
    solidPipeline.setPushConstant<glm::vec4>("color", mTitleBarColor);
    solidPipeline.pushConstants();
    mTitleBarQuad->onRender(solidPipeline);

    solidPipeline.setPushConstant<glm::vec4>("color", mCloseHovered ? mCloseButtonHoverColor : mCloseButtonColor);
    solidPipeline.pushConstants();
    mCloseButtonQuad->onRender(solidPipeline);
    solidPipeline.unbind(renderer);

    // Skipped mid-drag rather than drawn at its last (increasingly stale) position -
    // see this class's own doc comment. Caught up to the final position once the drag
    // ends (setRect() rebuilds it as soon as mDragging is false again).
    if (not mDragging && mTitleText) {
        auto& textPipeline = canvas.getTextPipeline();
        textPipeline.bind(renderer);
        textPipeline.setPushConstant<glm::vec4>("tint", mTitleTextColor);
        textPipeline.pushConstants();
        mTitleText->onRender(textPipeline);
        textPipeline.unbind(renderer);
    }
}

bool Window::onCursorMove(const glm::vec2& pointPx, const CursorEvent& event, IInputContext& input) {
    if (not isVisible() || not isEnabled()) {
        mCloseHovered = false;
        return false;
    }

    mCloseHovered = getCloseButtonRect().contains(pointPx);

    if (mDragging) {
        // Deferred to the next onUpdate() rather than applied here - see this class's
        // own doc comment on why rebuilding synchronously on every raw cursor-move event
        // (rather than once per rendered frame) is what turns a drag into a hang.
        mPendingDragPosition = pointPx - mDragOffset;
        mHasPendingDragMove = true;
        return true;
    }

    return Panel::onCursorMove(pointPx, event, input);
}

bool Window::onMouseButton(const glm::vec2& pointPx, const MouseButtonEvent& event, IInputContext& input) {
    if (not isVisible() || not isEnabled()) return false;

    bool isLeftPress = event.getButton() == GLFW_MOUSE_BUTTON_LEFT && event.getAction() == GLFW_PRESS;
    bool isLeftRelease = event.getButton() == GLFW_MOUSE_BUTTON_LEFT && event.getAction() == GLFW_RELEASE;

    if (isLeftPress && mRect.contains(pointPx)) {
        input.bringToFront(this);

        if (getCloseButtonRect().contains(pointPx)) {
            mClosePressed = true;
            input.captureMouse(this);
            return true;
        }
        if (getTitleBarRect().contains(pointPx)) {
            mDragging = true;
            mDragOffset = pointPx - mRect.position;
            input.captureMouse(this);
            return true;
        }
    }

    if (isLeftRelease) {
        if (mClosePressed) {
            mClosePressed = false;
            input.releaseMouse();
            if (getCloseButtonRect().contains(pointPx) && mOnClose) mOnClose();
            return true;
        }
        if (mDragging) {
            mDragging = false;
            input.releaseMouse();

            // Apply any not-yet-applied pending move now, rather than waiting for the
            // next onUpdate() - mDragging is already false at this point, so this also
            // rebuilds the title text at its final position (see setRect()). If no move
            // is pending (the last onUpdate() tick already applied it, with mDragging
            // still true then - so setRect() skipped the text rebuild), the rect is
            // already final but the text isn't - rebuild it explicitly instead of
            // leaving it stuck at its pre-drag position.
            if (mHasPendingDragMove) {
                translate(mPendingDragPosition - mRect.position);
                mHasPendingDragMove = false;
            } else {
                rebuildTitleText();
            }
            return true;
        }
    }

    return Panel::onMouseButton(pointPx, event, input);
}

} // namespace Aello::GUI
