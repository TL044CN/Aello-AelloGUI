/**
 * @file DebugListView.cpp
 * @author Shodan
 * @brief Implementation of DebugListView
 * @version 0.1
 * @date 2026-08-17
 *
 * @copyright Copyright (c) 2026
 *
 */
#include "Aello_GUI/Debug/DebugListView.hpp"
#include "Aello_GUI/Core/Canvas.hpp"

#include <algorithm>
#include <cmath>
#include <string_view>

namespace Aello::GUI {

DebugListView::DebugListView(std::shared_ptr<IFontAsset> font, const Rect& rect,
                             std::function<std::vector<std::string>()> snapshot)
    : mFont(std::move(font)), mSnapshot(std::move(snapshot)) {
    setRect(rect);

    mRowWidthPx = rect.size.x - kScrollBarThicknessPx;
    float rowsAreaHeight = rect.size.y - kScrollBarThicknessPx;
    int visibleRowCount = std::max(1, static_cast<int>(rowsAreaHeight / kRowHeightPx));
    for (int i = 0; i < visibleRowCount; ++i) {
        auto label = std::make_unique<Label>(mFont, "");
        label->setRect(
            Rect{glm::vec2(rect.position.x, rect.position.y + i * kRowHeightPx), glm::vec2(mRowWidthPx, kRowHeightPx)});
        mRows.push_back(static_cast<Label*>(addChild(std::move(label))));
    }

    auto verticalScrollBar = std::make_unique<ScrollBar>();
    verticalScrollBar->setRect(Rect{glm::vec2(rect.position.x + mRowWidthPx, rect.position.y),
                                    glm::vec2(kScrollBarThicknessPx, rowsAreaHeight)});
    mVerticalScrollBar = static_cast<ScrollBar*>(addChild(std::move(verticalScrollBar)));

    auto horizontalScrollBar = std::make_unique<ScrollBar>(Orientation::Horizontal);
    horizontalScrollBar->setRect(Rect{glm::vec2(rect.position.x, rect.position.y + rowsAreaHeight),
                                      glm::vec2(mRowWidthPx, kScrollBarThicknessPx)});
    mHorizontalScrollBar = static_cast<ScrollBar*>(addChild(std::move(horizontalScrollBar)));
}

std::string DebugListView::truncate(const std::string& text) const {
    if (Canvas::measureTextWidth(*mFont, text) <= mRowWidthPx) return text;

    static constexpr std::string_view kEllipsis = "...";
    std::string truncated = text;
    while (not truncated.empty() &&
           Canvas::measureTextWidth(*mFont, truncated + std::string(kEllipsis)) > mRowWidthPx) {
        truncated.pop_back();
    }
    return truncated + std::string(kEllipsis);
}

std::string DebugListView::applyHorizontalScroll(const std::string& text, float offsetPx) const {
    if (offsetPx <= 0.0f) return truncate(text);

    std::size_t startIndex = 0;
    while (startIndex < text.size() && Canvas::measureTextWidth(*mFont, text.substr(0, startIndex)) < offsetPx) {
        ++startIndex;
    }
    return truncate(text.substr(startIndex));
}

void DebugListView::refreshRows() {
    std::vector<std::string> items = mSnapshot();
    size_t total = items.size();
    size_t visibleRowCount = mRows.size();

    mVerticalScrollBar->setVisibleFraction(total > 0 ? std::min(1.0f, static_cast<float>(visibleRowCount) / total)
                                                     : 1.0f);
    size_t maxFirst = total > visibleRowCount ? total - visibleRowCount : 0;
    size_t first = static_cast<size_t>(mVerticalScrollBar->getPosition() * static_cast<float>(maxFirst));

    // Horizontal range is derived from the widest row CURRENTLY on screen,
    // not every loaded item - re-derived every refresh, so it tracks
    // whichever rows scrolling vertically brings into view.
    float maxWidth = 0.0f;
    for (size_t i = 0; i < visibleRowCount; ++i) {
        size_t index = first + i;
        if (index < total) maxWidth = std::max(maxWidth, Canvas::measureTextWidth(*mFont, items[index]));
    }
    mHorizontalScrollBar->setVisibleFraction(maxWidth > 0.0f ? std::min(1.0f, mRowWidthPx / maxWidth) : 1.0f);
    float maxScrollPx = std::max(0.0f, maxWidth - mRowWidthPx);
    float horizontalOffsetPx = mHorizontalScrollBar->getPosition() * maxScrollPx;

    for (size_t i = 0; i < visibleRowCount; ++i) {
        size_t index = first + i;
        mRows[i]->setText(index < total ? applyHorizontalScroll(items[index], horizontalOffsetPx) : "");
    }
}

bool DebugListView::onMouseScroll(const glm::vec2& pointPx, const MouseScrollEvent& event, IInputContext& input) {
    if (not isVisible() || not isEnabled()) return false;
    if (not mRect.contains(pointPx)) return false;
    return mVerticalScrollBar->onMouseScroll(mVerticalScrollBar->getRect().center(), event, input);
}

void DebugListView::onUpdate(float deltaTime) {
    Panel::onUpdate(deltaTime);

    for (const IWidget* w = this; w; w = w->getParent()) {
        if (not w->isVisible()) return; // this or an ancestor is hidden
    }
    refreshRows();
}

} // namespace Aello::GUI
