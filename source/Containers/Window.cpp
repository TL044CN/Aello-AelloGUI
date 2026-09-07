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

#include <Aello/Core/Logger.hpp>
#include <Aello/Renderer/IPipeline.hpp>
#include <Aello/Renderer/IRenderTarget.hpp>
#include <Aello/Renderer/IRenderer.hpp>

#include <GLFW/glfw3.h>

#include <Aello/Renderer/Scene/DrawCommand.hpp>

namespace Aello::GUI {

Window::Window(std::shared_ptr<IFontAsset> font, std::string title, const glm::vec4& backgroundColor)
    : Panel(backgroundColor), mFont(std::move(font)), mTitle(std::move(title)) {}

void Window::setOnClose(std::function<void()> callback) {
    mOnClose = std::move(callback);
}

bool Window::needsFreezeCapture() const {
    return mCaptureRequested;
}

Rect Window::getTitleBarRect() const {
    return Rect{mRect.position, glm::vec2(mRect.size.x, kTitleBarHeightPx)};
}

Rect Window::getCloseButtonRect() const {
    glm::vec2 position(mRect.position.x + mRect.size.x - kTitleBarPaddingPx - kCloseButtonSizePx,
                       mRect.position.y + (kTitleBarHeightPx - kCloseButtonSizePx) * 0.5f);
    return Rect{position, glm::vec2(kCloseButtonSizePx, kCloseButtonSizePx)};
}

Rect Window::getMinimizeButtonRect() const {
    Rect closeRect = getCloseButtonRect();
    glm::vec2 position(closeRect.position.x - kTitleBarPaddingPx - kMinimizeButtonSizePx,
                       mRect.position.y + (kTitleBarHeightPx - kMinimizeButtonSizePx) * 0.5f);
    return Rect{position, glm::vec2(kMinimizeButtonSizePx, kMinimizeButtonSizePx)};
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

    if (mMinimizeButtonQuad) mMinimizeButtonQuad->onDestroy(*mRenderer);
    mMinimizeButtonQuad = mCanvas->makeRect(getMinimizeButtonRect());
    mMinimizeButtonQuad->onInit(*mRenderer);
}

void Window::toggleMinimize() {
    if (mMinimized) {
        mMinimized = false;
        setRect(Rect{mRect.position, mExpandedRect.size});
        for (auto& child : mChildren)
            child->setVisible(true);
    } else {
        mExpandedRect = mRect;
        for (auto& child : mChildren)
            child->setVisible(false);
        mMinimized = true;
        setRect(Rect{mRect.position, glm::vec2(mRect.size.x, kTitleBarHeightPx)});
    }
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
    if (mFrozen) {
        if (mHasPendingDragMove) {
            mDragQuadOffsetPx = mPendingDragPosition - mRect.position;
            mHasPendingDragMove = false;
        }
        return;
    }

    if (mHasPendingDragMove) {
        translate(mPendingDragPosition - mRect.position);
        mHasPendingDragMove = false;
    }
    Panel::onUpdate(deltaTime);
}

void Window::performFreezeCapture(Canvas& canvas, IRenderer& renderer) {
    uint32_t fullWidth = canvas.getWindowWidth();
    uint32_t fullHeight = canvas.getWindowHeight();

    mCaptureRenderTarget = renderer.createColorRenderTarget(fullWidth, fullHeight, glm::vec4(0.0f));

    renderer.beginOffscreenPass(*mCaptureRenderTarget);
    canvas.beginCapture(renderer, *mCaptureRenderTarget);
    onPaint(canvas, renderer);
    canvas.endCapture();
    renderer.endOffscreenPass();

    UVRect windowRegion;
    windowRegion.offset = {mRect.position.x / static_cast<float>(fullWidth),
                           mRect.position.y / static_cast<float>(fullHeight)};
    windowRegion.scale = {mRect.size.x / static_cast<float>(fullWidth), mRect.size.y / static_cast<float>(fullHeight)};

    canvas.getDragQuadPipeline().bindTexture("dragTexture", mCaptureRenderTarget->getTexture());
    mDragQuad = canvas.makeDragQuad(mRect, windowRegion);
    mDragQuad->onInit(renderer);

    mDragQuadOffsetPx = glm::vec2(0.0f, 0.0f);
    mCaptureRequested = false;
    mFrozen = true;

    AELLO_LOG_INFO("Aello_GUI",
                   "Window drag-freeze captured: target={}x{}, "
                   "rect=({},{})+({}x{}), uv=({},{})+({}x{})",
                   fullWidth, fullHeight, mRect.position.x, mRect.position.y, mRect.size.x, mRect.size.y,
                   windowRegion.offset.x, windowRegion.offset.y, windowRegion.scale.x, windowRegion.scale.y);
}

void Window::onDetach(IRenderer& renderer) {
    if (mTitleText) {
        mTitleText->onDestroy(renderer);
        mTitleText.reset();
    }
    if (mMinimizeButtonQuad) {
        mMinimizeButtonQuad->onDestroy(renderer);
        mMinimizeButtonQuad.reset();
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

    if (mFrozen) {
        auto& dragPipeline = canvas.getDragQuadPipeline();
        dragPipeline.bind(renderer);
        dragPipeline.setPushConstant<glm::vec2>("offsetNdc", canvas.toNdcSize(mDragQuadOffsetPx));
        dragPipeline.pushConstants();
        Aello::submitDrawCommands(dragPipeline, *mDragQuad);
        dragPipeline.unbind(renderer);
        return; // real chrome/content subtree is entirely skipped while frozen
    }

    Panel::onPaint(canvas, renderer);

    auto& solidPipeline = canvas.getSolidPipeline();
    solidPipeline.bind(renderer);
    solidPipeline.setPushConstant<glm::vec4>("color", mTitleBarColor);
    solidPipeline.pushConstants();
    Aello::submitDrawCommands(solidPipeline, *mTitleBarQuad);

    solidPipeline.setPushConstant<glm::vec4>("color", mCloseHovered ? mCloseButtonHoverColor : mCloseButtonColor);
    solidPipeline.pushConstants();
    Aello::submitDrawCommands(solidPipeline, *mCloseButtonQuad);

    solidPipeline.setPushConstant<glm::vec4>("color",
                                             mMinimizeHovered ? mMinimizeButtonHoverColor : mMinimizeButtonColor);
    solidPipeline.pushConstants();
    Aello::submitDrawCommands(solidPipeline, *mMinimizeButtonQuad);
    solidPipeline.unbind(renderer);

    if (mTitleText) {
        auto& textPipeline = canvas.getTextPipeline();
        textPipeline.bind(renderer);
        textPipeline.setPushConstant<glm::vec4>("tint", mTitleTextColor);
        textPipeline.pushConstants();
        Aello::submitDrawCommands(textPipeline, *mTitleText);
        textPipeline.unbind(renderer);
    }
}

bool Window::onCursorMove(const glm::vec2& pointPx, const CursorEvent& event, IInputContext& input) {
    if (not isVisible() || not isEnabled()) {
        mCloseHovered = false;
        return false;
    }

    mCloseHovered = getCloseButtonRect().contains(pointPx);
    mMinimizeHovered = getMinimizeButtonRect().contains(pointPx);

    if (mDragging) {
        mPendingDragPosition = pointPx - mDragOffset;
        mHasPendingDragMove = true;
        mDragHasMoved = true;
        if (not mFrozen) mCaptureRequested = true;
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
        if (getMinimizeButtonRect().contains(pointPx)) {
            mMinimizePressed = true;
            input.captureMouse(this);
            return true;
        }
        if (getTitleBarRect().contains(pointPx)) {
            mDragging = true;
            mDragOffset = pointPx - mRect.position;
            mDragHasMoved = false;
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
        if (mMinimizePressed) {
            mMinimizePressed = false;
            input.releaseMouse();
            if (getMinimizeButtonRect().contains(pointPx)) toggleMinimize();
            return true;
        }
        if (mDragging) {
            mDragging = false;
            input.releaseMouse();

            if (mFrozen) {
                glm::vec2 offsetPx = mHasPendingDragMove ? mPendingDragPosition - mRect.position : mDragQuadOffsetPx;
                glm::vec2 finalPosition = mDragHasMoved ? mRect.position + offsetPx : mRect.position;
                mHasPendingDragMove = false;

                mFrozen = false;
                translate(finalPosition - mRect.position);

                if (mDragQuad && mRenderer) {
                    mDragQuad->onDestroy(*mRenderer);
                    mDragQuad.reset();
                }
                mCaptureRenderTarget.reset();
            } else if (mHasPendingDragMove) {
                translate(mPendingDragPosition - mRect.position);
                mHasPendingDragMove = false;
                mCaptureRequested = false;
            } else {
                mCaptureRequested = false;
                rebuildTitleText();
            }
            return true;
        }
    }

    return Panel::onMouseButton(pointPx, event, input);
}

} // namespace Aello::GUI
