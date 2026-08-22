/**
 * @file PreviewListView.cpp
 * @author Shodan
 * @brief Implementation of PreviewListView
 * @version 0.1
 * @date 2026-08-17
 *
 * @copyright Copyright (c) 2026
 *
 */
#include "Aello_GUI/Debug/PreviewListView.hpp"
#include "Aello_GUI/Controls/Label.hpp"
#include "Aello_GUI/Debug/AtlasThumbnailWidget.hpp"
#include "Aello_GUI/Debug/ClickablePanel.hpp"
#include "Aello_GUI/Layout/BoxSizer.hpp"

#include <algorithm>

namespace Aello::GUI {

PreviewListView::PreviewListView(std::shared_ptr<IFontAsset> font, const Rect& rect, const glm::vec2& previewSize,
                                 std::vector<Entry> entries, DebugPreviewAtlasHandle atlasHandle)
    : mFont(std::move(font)), mPreviewSize(previewSize), mEntries(std::move(entries)),
      mAtlasHandle(std::move(atlasHandle)) {
    setRect(rect);
    mRowWidthPx = rect.size.x - kScrollBarWidthPx;

    float rowHeight = mPreviewSize.y + 2.0f * kRowBorderPx;
    int visibleRowCount = std::max(1, static_cast<int>(rect.size.y / rowHeight));
    mSlots.resize(static_cast<std::size_t>(visibleRowCount));

    auto scrollBar = std::make_unique<ScrollBar>();
    scrollBar->setRect(
        Rect{glm::vec2(rect.position.x + mRowWidthPx, rect.position.y), glm::vec2(kScrollBarWidthPx, rect.size.y)});
    mScrollBar = static_cast<ScrollBar*>(addChild(std::move(scrollBar)));
}

void PreviewListView::rebuildSlot(std::size_t slotIndex, std::size_t entryIndex) {
    Slot& slot = mSlots[slotIndex];
    if (slot.row) {
        if (mRenderer) slot.row->onDetach(*mRenderer);
        std::erase_if(mChildren, [&](const std::unique_ptr<IWidget>& child) {
            return child.get() == slot.row;
        });
        slot.row = nullptr;
    }
    slot.entryIndex = entryIndex;
    if (entryIndex >= mEntries.size()) return;

    const Entry& entry = mEntries[entryIndex];
    float rowHeight = mPreviewSize.y + 2.0f * kRowBorderPx;
    auto row = std::make_unique<ClickablePanel>();
    row->setRect(Rect{glm::vec2(mRect.position.x, mRect.position.y + static_cast<float>(slotIndex) * rowHeight),
                      glm::vec2(mRowWidthPx, rowHeight)});
    row->setSizer(std::make_unique<BoxSizer>(Orientation::Horizontal));
    row->addChild(
        std::make_unique<AtlasThumbnailWidget>(mPreviewSize, mAtlasHandle.pipeline, entry.uvRect, entry.renderSize),
        0.0f, kRowBorderPx);
    row->addChild(std::make_unique<Label>(mFont, entry.caption), 1.0f, kRowBorderPx);
    if (entry.onClick) row->setOnClick(entry.onClick);

    slot.row = static_cast<Panel*>(addChild(std::move(row)));
    if (mCanvas && mRenderer) slot.row->onAttach(*mCanvas, *mRenderer);
}

void PreviewListView::refreshSlots() {
    std::size_t total = mEntries.size();
    std::size_t visibleRowCount = mSlots.size();

    mScrollBar->setVisibleFraction(total > 0 ? std::min(1.0f, static_cast<float>(visibleRowCount) / total) : 1.0f);

    std::size_t maxFirst = total > visibleRowCount ? total - visibleRowCount : 0;
    auto first = static_cast<std::size_t>(mScrollBar->getPosition() * static_cast<float>(maxFirst));

    for (std::size_t i = 0; i < visibleRowCount; ++i) {
        std::size_t entryIndex = first + i;
        if (mSlots[i].entryIndex != entryIndex) rebuildSlot(i, entryIndex);
    }
}

void PreviewListView::onAttach(Canvas& canvas, IRenderer& renderer) {
    Panel::onAttach(canvas, renderer);
    refreshSlots();
}

bool PreviewListView::onMouseScroll(const glm::vec2& pointPx, const MouseScrollEvent& event, IInputContext& input) {
    if (not isVisible() || not isEnabled()) return false;
    if (not mRect.contains(pointPx)) return false;
    // Route through mScrollBar's own onMouseScroll (reusing its step/clamp logic and
    // mOnScroll callback) rather than duplicating it - passing its own center
    // guarantees its internal `mRect.contains(pointPx)` check passes regardless of
    // where over the list the cursor actually is.
    return mScrollBar->onMouseScroll(mScrollBar->getRect().center(), event, input);
}

void PreviewListView::onUpdate(float deltaTime) {
    Panel::onUpdate(deltaTime);

    for (const IWidget* w = this; w; w = w->getParent()) {
        if (not w->isVisible()) return; // this or an ancestor is hidden
    }
    refreshSlots();
}

} // namespace Aello::GUI
