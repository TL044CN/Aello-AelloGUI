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
        // Restore mExpandedRect's SIZE at the CURRENT position, not mExpandedRect's
        // own (stale) position - IWidget::translate() (dragging) keeps
        // mRect.position correct the whole time a window is minimized (it moves
        // this window's own rect and every child by the same delta, whether
        // minimized or not - see its own doc comment), but mExpandedRect itself is
        // only ever captured once, at the moment minimize() was called, and never
        // updated afterward. Using it wholesale here would snap the window's own
        // background/title bar back to wherever it was BEFORE any drag that
        // happened while minimized, while every content child (already correctly
        // moved by that same drag) stayed at the new position - exactly the
        // "background jumps back, content doesn't" bug this fixes.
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
        return; // real subtree is untouched while frozen - see this class's own doc
                // comment
    }

    if (mHasPendingDragMove) {
        translate(mPendingDragPosition - mRect.position);
        mHasPendingDragMove = false;
    }
    Panel::onUpdate(deltaTime);
}

void Window::performFreezeCapture(Canvas& canvas, IRenderer& renderer) {
    // Captured at the SAME size as the canvas's own fixed NDC space (the whole
    // app window), not just this window's own (much smaller) rect - every
    // widget's already- built vertex geometry has its NDC position baked in via
    // Canvas::toNdcPoint(), which is a fraction of the FULL window's dimensions.
    // Capturing into a target sized to only this window's rect would keep that
    // same full-window-relative NDC data, so it would render into a tiny sliver
    // in one corner of the (much smaller) capture target instead of filling it -
    // the rest would stay at the transparent clear color. Capturing at full size
    // keeps every widget's geometry in exactly the position it would occupy in
    // the main pass; only the drag quad's UV rect (below) crops down to just this
    // window's own slice of that full capture afterward.
    uint32_t fullWidth = canvas.getWindowWidth();
    uint32_t fullHeight = canvas.getWindowHeight();

    // Transparent clear - this window's own background is semi-transparent by
    // default, and the captured texture gets alpha-blended again over the live
    // scene once it's sampled by the drag quad, so it must not carry an opaque
    // backdrop of its own.
    mCaptureRenderTarget = renderer.createColorRenderTarget(fullWidth, fullHeight, glm::vec4(0.0f));

    renderer.beginOffscreenPass(*mCaptureRenderTarget);
    // Builds fresh offscreen pipeline twins against THIS target and switches
    // getSolidPipeline()/getTextPipeline() to return them.
    canvas.beginCapture(renderer, *mCaptureRenderTarget);
    // mFrozen is still false here - this recurses into the real subtree exactly
    // like a normal paint, just recording into the offscreen pass instead of the
    // main pass.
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
        mDragQuad->onRender(dragPipeline);
        dragPipeline.unbind(renderer);
        return; // real chrome/content subtree is entirely skipped while frozen
    }

    Panel::onPaint(canvas, renderer);

    auto& solidPipeline = canvas.getSolidPipeline();
    solidPipeline.bind(renderer);
    solidPipeline.setPushConstant<glm::vec4>("color", mTitleBarColor);
    solidPipeline.pushConstants();
    mTitleBarQuad->onRender(solidPipeline);

    solidPipeline.setPushConstant<glm::vec4>("color", mCloseHovered ? mCloseButtonHoverColor : mCloseButtonColor);
    solidPipeline.pushConstants();
    mCloseButtonQuad->onRender(solidPipeline);

    solidPipeline.setPushConstant<glm::vec4>("color",
                                             mMinimizeHovered ? mMinimizeButtonHoverColor : mMinimizeButtonColor);
    solidPipeline.pushConstants();
    mMinimizeButtonQuad->onRender(solidPipeline);
    solidPipeline.unbind(renderer);

    // This branch is now only ever reached either fully idle, or exactly once
    // (from performFreezeCapture()'s call into this same method) - never
    // mid-drag, since a real drag now paints the mFrozen branch above instead -
    // so mTitleText is never stale here the way it could be under the old
    // per-frame-translate() scheme.
    if (mTitleText) {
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
    mMinimizeHovered = getMinimizeButtonRect().contains(pointPx);

    if (mDragging) {
        // Deferred to the next onUpdate() rather than applied here - see this
        // class's own doc comment on why rebuilding synchronously on every raw
        // cursor-move event (rather than once per rendered frame) is what turns a
        // drag into a hang.
        mPendingDragPosition = pointPx - mDragOffset;
        mHasPendingDragMove = true;
        mDragHasMoved = true;

        // Request the freeze-capture on the FIRST actual movement, not on the
        // initial press (onMouseButton) - a plain click-and-release with no
        // movement in between should never pay for a capture at all. Guarded on
        // `not mFrozen` so a cursor move arriving after the capture already
        // happened doesn't re-trigger one: a second capture while already frozen
        // would photograph the drag quad itself (onPaint()'s frozen branch) instead
        // of the real subtree.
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
            // mCaptureRequested is NOT set here - see onCursorMove()'s own comment on
            // why it's only requested once real movement happens, not on press.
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
                // mDragHasMoved (not mHasPendingDragMove, which onUpdate() may have
                // already consumed into mDragQuadOffsetPx and cleared to false) is the
                // correct "did this drag actually move" check here - see its own doc
                // comment. Any not-yet-consumed mHasPendingDragMove is folded in too,
                // so a move that arrived after the last onUpdate() isn't dropped.
                glm::vec2 offsetPx = mHasPendingDragMove ? mPendingDragPosition - mRect.position : mDragQuadOffsetPx;
                glm::vec2 finalPosition = mDragHasMoved ? mRect.position + offsetPx : mRect.position;
                mHasPendingDragMove = false;

                // Resume normal onUpdate()/onPaint() before the real rebuild below, so
                // translate() below rebuilds the real subtree rather than being
                // skipped.
                mFrozen = false;
                translate(finalPosition - mRect.position);

                // Safe to tear down now with no new synchronization: translate() above
                // is guaranteed to have just hit IPipeline::destroyVertexBuffer()'s
                // vkQueueWaitIdle at least once (via rebuildQuads()), so no in-flight
                // command buffer can still be sampling mCaptureRenderTarget's texture.
                if (mDragQuad && mRenderer) {
                    mDragQuad->onDestroy(*mRenderer);
                    mDragQuad.reset();
                }
                mCaptureRenderTarget.reset();
            } else if (mHasPendingDragMove) {
                // Moved, but released before the capture ever got a chance to run
                // (e.g. press+move+release all landed within one pollEvents() batch,
                // faster than a single frame) - apply the move directly, same as
                // before this feature existed.
                translate(mPendingDragPosition - mRect.position);
                mHasPendingDragMove = false;
                mCaptureRequested = false;
            } else {
                // A plain click, or a drag that moved and got frozen but the capture
                // was requested and immediately superseded - nothing to move.
                mCaptureRequested = false;
                rebuildTitleText();
            }
            return true;
        }
    }

    return Panel::onMouseButton(pointPx, event, input);
}

} // namespace Aello::GUI
