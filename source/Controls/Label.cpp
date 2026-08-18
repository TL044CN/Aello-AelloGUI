/**
 * @file Label.cpp
 * @author Shodan
 * @brief Implementation of Label
 * @version 0.1
 * @date 2026-08-06
 *
 * @copyright Copyright (c) 2026
 *
 */

#include "Aello_GUI/Controls/Label.hpp"
#include "Aello_GUI/Core/Canvas.hpp"

#include <Aello/Renderer/IPipeline.hpp>
#include <Aello/Renderer/IRenderer.hpp>

namespace Aello::GUI {

Label::Label(std::shared_ptr<IFontAsset> font, std::string text, const glm::vec4& color)
    : mFont(std::move(font)), mText(std::move(text)), mColor(color) {}

const std::string& Label::getText() const {
    return mText;
}

void Label::setColor(const glm::vec4& color) {
    mColor = color;
}

const glm::vec4& Label::getColor() const {
    return mColor;
}

glm::vec2 Label::getMinSize() const {
    return glm::vec2(Canvas::measureTextWidth(*mFont, mText), static_cast<float>(mFont->getPixelHeight()));
}

void Label::rebuildText() {
    if (not mCanvas || not mRenderer) return;

    if (mTextRenderable) {
        mTextRenderable->onDestroy(*mRenderer);
        mTextRenderable.reset();
    }

    glm::vec2 baselineOrigin = mRect.position + glm::vec2(0.0f, mFont->getAscenderPx());
    mTextRenderable = mCanvas->makeText(*mFont, mText, baselineOrigin);
    mTextRenderable->onInit(*mRenderer);
}

void Label::setText(std::string text) {
    if (text == mText) return;
    mText = std::move(text);
    rebuildText();
}

void Label::setRect(const Rect& rect) {
    IWidget::setRect(rect);
    rebuildText();
}

void Label::onAttach(Canvas& canvas, IRenderer& renderer) {
    mCanvas = &canvas;
    mRenderer = &renderer;
    rebuildText();
    IWidget::onAttach(canvas, renderer);
}

void Label::onDetach(IRenderer& renderer) {
    if (mTextRenderable) {
        mTextRenderable->onDestroy(renderer);
        mTextRenderable.reset();
    }
    mCanvas = nullptr;
    mRenderer = nullptr;
    IWidget::onDetach(renderer);
}

void Label::onPaint(Canvas& canvas, IRenderer& renderer) {
    if (not isVisible()) return;

    auto& pipeline = canvas.getTextPipeline();
    pipeline.bind(renderer);
    pipeline.setPushConstant<glm::vec4>("tint", mColor);
    pipeline.pushConstants();
    mTextRenderable->onRender(pipeline);
    pipeline.unbind(renderer);

    IWidget::onPaint(canvas, renderer);
}

} // namespace Aello::GUI
