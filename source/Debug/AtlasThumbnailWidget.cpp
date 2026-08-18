/**
 * @file AtlasThumbnailWidget.cpp
 * @author Shodan
 * @brief Implementation of AtlasThumbnailWidget
 * @version 0.1
 * @date 2026-08-18
 *
 * @copyright Copyright (c) 2026
 *
 */
#include "Aello_GUI/Debug/AtlasThumbnailWidget.hpp"
#include "Aello_GUI/Core/Canvas.hpp"

#include <Aello/Renderer/IPipeline.hpp>
#include <Aello/Renderer/IRenderer.hpp>

namespace Aello::GUI {

AtlasThumbnailWidget::AtlasThumbnailWidget(const glm::vec2& size, std::shared_ptr<IPipeline> pipeline,
                                           const UVRect& uvRect)
    : mPreviewSize(size), mPipeline(std::move(pipeline)), mUVRect(uvRect) {}

void AtlasThumbnailWidget::setRect(const Rect& rect) {
    IWidget::setRect(rect);
    rebuildQuad();
}

void AtlasThumbnailWidget::rebuildQuad() {
    if (not mCanvas || not mRenderer) return;
    if (mQuad) mQuad->onDestroy(*mRenderer);
    mQuad = std::make_unique<RScreenQuad>(mPipeline, mCanvas->toNdcPoint(mRect.center()),
                                          mCanvas->toNdcSize(mRect.size), mUVRect);
    mQuad->onInit(*mRenderer);
}

void AtlasThumbnailWidget::onAttach(Canvas& canvas, IRenderer& renderer) {
    mCanvas = &canvas;
    mRenderer = &renderer;
    rebuildQuad();
    IWidget::onAttach(canvas, renderer);
}

void AtlasThumbnailWidget::onDetach(IRenderer& renderer) {
    if (mQuad) mQuad->onDestroy(renderer);
    mQuad.reset();
    IWidget::onDetach(renderer);
}

void AtlasThumbnailWidget::onPaint(Canvas& canvas, IRenderer& renderer) {
    if (not isVisible() || not mQuad) return;
    // This widget's pipeline is only ever built against the main pass - see
    // TexturePreviewWidget::onPaint()'s own doc comment, the same reasoning applies here.
    if (canvas.isCapturing()) return;

    mPipeline->bind(renderer);
    mQuad->onRender(*mPipeline);
    mPipeline->unbind(renderer);

    IWidget::onPaint(canvas, renderer);
}

} // namespace Aello::GUI
