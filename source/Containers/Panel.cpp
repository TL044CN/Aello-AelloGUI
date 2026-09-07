/**
 * @file Panel.cpp
 * @author Shodan
 * @brief Implementation of Panel
 * @version 0.1
 * @date 2026-08-06
 *
 * @copyright Copyright (c) 2026
 *
 */

#include "Aello_GUI/Containers/Panel.hpp"
#include "Aello_GUI/Core/Canvas.hpp"

#include <Aello/Renderer/IPipeline.hpp>
#include <Aello/Renderer/IRenderer.hpp>

#include <Aello/Renderer/Scene/DrawCommand.hpp>

namespace Aello::GUI {

Panel::Panel(const glm::vec4& backgroundColor) : mBackgroundColor(backgroundColor) {}

IWidget* Panel::addChild(std::unique_ptr<IWidget> child, float proportion, float borderPx) {
    IWidget* ptr = IWidget::addChild(std::move(child));
    if (mSizer) mSizer->add(ptr, proportion, borderPx);
    return ptr;
}

void Panel::setSizer(std::unique_ptr<ISizer> sizer) {
    mSizer = std::move(sizer);
}

ISizer* Panel::getSizer() const {
    return mSizer.get();
}

const glm::vec4& Panel::getBackgroundColor() const {
    return mBackgroundColor;
}

Rect Panel::getContentRect() const {
    return mRect;
}

void Panel::setRect(const Rect& rect) {
    IWidget::setRect(rect);
    if (mBackgroundQuad && mCanvas && mRenderer) {
        mBackgroundQuad->onDestroy(*mRenderer);
        mBackgroundQuad = mCanvas->makeRect(mRect);
        mBackgroundQuad->onInit(*mRenderer);
    }
}

void Panel::onAttach(Canvas& canvas, IRenderer& renderer) {
    mCanvas = &canvas;
    mRenderer = &renderer;

    mBackgroundQuad = canvas.makeRect(mRect);
    mBackgroundQuad->onInit(renderer);

    if (mSizer) mSizer->layout(getContentRect());

    IWidget::onAttach(canvas, renderer);
}

void Panel::onDetach(IRenderer& renderer) {
    if (mBackgroundQuad) {
        mBackgroundQuad->onDestroy(renderer);
        mBackgroundQuad.reset();
    }
    mCanvas = nullptr;
    mRenderer = nullptr;
    IWidget::onDetach(renderer);
}

void Panel::onPaint(Canvas& canvas, IRenderer& renderer) {
    if (not isVisible()) return;

    auto& pipeline = canvas.getSolidPipeline();
    pipeline.bind(renderer);
    pipeline.setPushConstant<glm::vec4>("color", mBackgroundColor);
    pipeline.pushConstants();
    Aello::submitDrawCommands(pipeline, *mBackgroundQuad);
    pipeline.unbind(renderer);

    IWidget::onPaint(canvas, renderer);
}

} // namespace Aello::GUI
