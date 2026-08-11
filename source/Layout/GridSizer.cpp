/**
 * @file GridSizer.cpp
 * @author Shodan
 * @brief Implementation of GridSizer
 * @version 0.1
 * @date 2026-08-06
 *
 * @copyright Copyright (c) 2026
 *
 */

#include "Aello_GUI/Layout/GridSizer.hpp"
#include "Aello_GUI/Core/IWidget.hpp"

#include <algorithm>

namespace Aello::GUI {

GridSizer::GridSizer(uint32_t rows, uint32_t cols) : mRows(rows), mCols(cols) {}

void GridSizer::add(IWidget* widget, float proportion, float borderPx) {
    mItems.push_back(Item{widget, borderPx});
}

void GridSizer::layout(const Rect& availableRect) {
    if (mCols == 0 || mRows == 0) return;

    float cellWidth = availableRect.size.x / static_cast<float>(mCols);
    float cellHeight = availableRect.size.y / static_cast<float>(mRows);

    for (std::size_t i = 0; i < mItems.size(); ++i) {
        const auto& item = mItems[i];
        uint32_t row = static_cast<uint32_t>(i) / mCols;
        uint32_t col = static_cast<uint32_t>(i) % mCols;

        glm::vec2 cellOrigin = availableRect.position +
                               glm::vec2(static_cast<float>(col) * cellWidth, static_cast<float>(row) * cellHeight);

        Rect itemRect;
        itemRect.position = cellOrigin + glm::vec2(item.borderPx, item.borderPx);
        itemRect.size = glm::vec2(std::max(0.0f, cellWidth - 2.0f * item.borderPx),
                                  std::max(0.0f, cellHeight - 2.0f * item.borderPx));
        item.widget->setRect(itemRect);
    }
}

} // namespace Aello::GUI
