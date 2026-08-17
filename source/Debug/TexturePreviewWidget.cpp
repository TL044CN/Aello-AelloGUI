/**
 * @file TexturePreviewWidget.cpp
 * @author Shodan
 * @brief Implementation of TexturePreviewWidget
 * @version 0.1
 * @date 2026-08-17
 *
 * @copyright Copyright (c) 2026
 *
 */
#include "Aello_GUI/Debug/TexturePreviewWidget.hpp"
#include "Aello_GUI/Core/Canvas.hpp"

#include <Aello/Renderer/IPipeline.hpp>
#include <Aello/Renderer/IRenderer.hpp>

namespace Aello::GUI {

TexturePreviewWidget::TexturePreviewWidget(const glm::vec2& size, BindFn bindFn, const UVRect& uvRect)
    : mPreviewSize(size), mBindFn(std::move(bindFn)), mUVRect(uvRect) {}

void TexturePreviewWidget::setRect(const Rect& rect) {
    IWidget::setRect(rect);
    rebuildQuad();
}

void TexturePreviewWidget::rebuildQuad() {
    if (not mCanvas || not mRenderer || not mPipeline) return;
    if (mQuad) mQuad->onDestroy(*mRenderer);
    mQuad = std::make_unique<RScreenQuad>(mPipeline, mCanvas->toNdcPoint(mRect.center()),
                                          mCanvas->toNdcSize(mRect.size), mUVRect);
    mQuad->onInit(*mRenderer);
}

void TexturePreviewWidget::onAttach(Canvas& canvas, IRenderer& renderer) {
    mCanvas = &canvas;
    mRenderer = &renderer;
    mPipeline = canvas.createTexturePreviewPipeline(renderer);
    if (mBindFn) mTexture = mBindFn(*mPipeline);
    rebuildQuad();
    IWidget::onAttach(canvas, renderer);
}

void TexturePreviewWidget::onDetach(IRenderer& renderer) {
    if (mQuad) mQuad->onDestroy(renderer);
    mQuad.reset();
    IWidget::onDetach(renderer);
}

void TexturePreviewWidget::onPaint(Canvas& canvas, IRenderer& renderer) {
    if (not isVisible() || not mQuad) return;
    if (mTexture and not mTexture->isReady()) return;
    // This widget's pipeline is only ever built against the main pass (see
    // onAttach()) - drawing with it while a Window's drag-freeze capture is
    // recording into an offscreen render pass would bind an incompatible
    // pipeline (see Canvas::isCapturing()'s own doc comment). Skipped rather
    // than given its own offscreen twin - a preview thumbnail just doesn't
    // appear in the captured drag-ghost image for the drag's duration, a
    // minor cosmetic gap compared to the alternative of doubling every
    // preview's pipeline count.
    if (canvas.isCapturing()) return;

    mPipeline->bind(renderer);
    mQuad->onRender(*mPipeline);
    mPipeline->unbind(renderer);

    IWidget::onPaint(canvas, renderer);
}

} // namespace Aello::GUI
