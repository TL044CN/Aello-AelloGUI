/**
 * @file AssetPreviewViewportWidget.cpp
 * @author Shodan
 * @brief Implementation of AssetPreviewViewportWidget
 * @version 0.1
 * @date 2026-08-18
 *
 * @copyright Copyright (c) 2026
 *
 */
#include "Aello_GUI/Debug/AssetPreviewViewportWidget.hpp"
#include "Aello_GUI/Core/IInputContext.hpp"

#include <Aello/Renderer/IPipeline.hpp>
#include <Aello/Renderer/ITexture.hpp>

#include <GLFW/glfw3.h>

namespace Aello::GUI {

AssetPreviewViewportWidget::AssetPreviewViewportWidget(const glm::vec2& size, AssetPreviewLayer& layer)
    : mLayer(layer) {
    mThumbnail =
        std::make_unique<TexturePreviewWidget>(size, [&layer](IPipeline& pipeline) -> std::unique_ptr<ITexture> {
            pipeline.bindTexture("dragTexture", layer.getRenderTarget()->getTexture());
            return nullptr;
        });
}

void AssetPreviewViewportWidget::setRect(const Rect& rect) {
    IWidget::setRect(rect);
    mThumbnail->setRect(rect);
}

void AssetPreviewViewportWidget::onAttach(Canvas& canvas, IRenderer& renderer) {
    mThumbnail->onAttach(canvas, renderer);
    IWidget::onAttach(canvas, renderer);
}

void AssetPreviewViewportWidget::onDetach(IRenderer& renderer) {
    mThumbnail->onDetach(renderer);
    IWidget::onDetach(renderer);
}

void AssetPreviewViewportWidget::onPaint(Canvas& canvas, IRenderer& renderer) {
    mThumbnail->onPaint(canvas, renderer);
    IWidget::onPaint(canvas, renderer);
}

bool AssetPreviewViewportWidget::onCursorMove(const glm::vec2& pointPx, const CursorEvent& /*event*/,
                                              IInputContext& /*input*/) {
    glm::vec2 delta(0.0f);
    if (mHasLastCursorPos) delta = pointPx - mLastCursorPx;
    mLastCursorPx = pointPx;
    mHasLastCursorPos = true;

    if (mDragging) {
        mLayer.getOrbitController().onMouseMove(delta.x, delta.y);
        return true;
    }
    if (mPanning) {
        if (auto* camera = mLayer.getCamera()) {
            constexpr float kPanSpeed = 0.003f;
            auto& controller = mLayer.getOrbitController();
            float scale = kPanSpeed * controller.getDistance();
            glm::vec3 pan = -camera->getRight() * (delta.x * scale) + camera->getUp() * (delta.y * scale);
            controller.setTarget(controller.getTarget() + pan);
        }
        return true;
    }
    return false;
}

bool AssetPreviewViewportWidget::onMouseButton(const glm::vec2& pointPx, const MouseButtonEvent& event,
                                               IInputContext& input) {
    if (event.getButton() == GLFW_MOUSE_BUTTON_LEFT) {
        if (event.getAction() == GLFW_PRESS) {
            if (not hitTest(pointPx) || mLayer.getMode() != AssetPreviewMode::Object3D) return false;
            mDragging = true;
            mLayer.getOrbitController().onMouseButton(GLFW_MOUSE_BUTTON_LEFT, GLFW_PRESS);
            input.captureMouse(this);
            return true;
        }
        if (event.getAction() == GLFW_RELEASE && mDragging) {
            mDragging = false;
            mLayer.getOrbitController().onMouseButton(GLFW_MOUSE_BUTTON_LEFT, GLFW_RELEASE);
            input.releaseMouse();
            return true;
        }
    } else if (event.getButton() == GLFW_MOUSE_BUTTON_RIGHT) {
        if (event.getAction() == GLFW_PRESS) {
            if (not hitTest(pointPx)) return false;
            mPanning = true;
            input.captureMouse(this);
            return true;
        }
        if (event.getAction() == GLFW_RELEASE && mPanning) {
            mPanning = false;
            input.releaseMouse();
            return true;
        }
    }
    return false;
}

bool AssetPreviewViewportWidget::onMouseScroll(const glm::vec2& pointPx, const MouseScrollEvent& event,
                                               IInputContext& /*input*/) {
    if (not hitTest(pointPx)) return false;
    mLayer.getOrbitController().onMouseScroll(event.getOffsetY());
    return true;
}

} // namespace Aello::GUI
