/**
 * @file BoxSizer.cpp
 * @author Shodan
 * @brief Implementation of BoxSizer
 * @version 0.1
 * @date 2026-08-06
 *
 * @copyright Copyright (c) 2026
 *
 */

#include "Aello_GUI/Layout/BoxSizer.hpp"
#include "Aello_GUI/Core/IWidget.hpp"

#include <algorithm>

namespace Aello::GUI {

BoxSizer::BoxSizer(Orientation orientation) : mOrientation(orientation) {}

void BoxSizer::add(IWidget* widget, float proportion, float borderPx) {
    mItems.push_back(Item{widget, proportion, borderPx});
}

void BoxSizer::layout(const Rect& availableRect) {
    bool horizontal = mOrientation == Orientation::Horizontal;
    float availableMain = horizontal ? availableRect.size.x : availableRect.size.y;
    float availableCross = horizontal ? availableRect.size.y : availableRect.size.x;

    float totalFixedMain = 0.0f;
    float totalProportion = 0.0f;
    float totalBorderMain = 0.0f;
    for (const auto& item : mItems) {
        glm::vec2 minSize = item.widget->getMinSize();
        totalBorderMain += 2.0f * item.borderPx;
        if (item.proportion > 0.0f) {
            totalProportion += item.proportion;
        } else {
            totalFixedMain += horizontal ? minSize.x : minSize.y;
        }
    }

    float leftoverMain = std::max(0.0f, availableMain - totalFixedMain - totalBorderMain);

    float cursor = horizontal ? availableRect.position.x : availableRect.position.y;
    float crossOrigin = horizontal ? availableRect.position.y : availableRect.position.x;

    for (const auto& item : mItems) {
        cursor += item.borderPx;

        float mainSize;
        if (item.proportion > 0.0f && totalProportion > 0.0f) {
            mainSize = leftoverMain * (item.proportion / totalProportion);
        } else {
            glm::vec2 minSize = item.widget->getMinSize();
            mainSize = horizontal ? minSize.x : minSize.y;
        }

        float crossSize = std::max(0.0f, availableCross - 2.0f * item.borderPx);
        float crossPos = crossOrigin + item.borderPx;

        Rect itemRect;
        if (horizontal) {
            itemRect.position = glm::vec2(cursor, crossPos);
            itemRect.size = glm::vec2(mainSize, crossSize);
        } else {
            itemRect.position = glm::vec2(crossPos, cursor);
            itemRect.size = glm::vec2(crossSize, mainSize);
        }
        item.widget->setRect(itemRect);

        cursor += mainSize + item.borderPx;
    }
}

float BoxSizer::computeMinMainSize() const {
    bool horizontal = mOrientation == Orientation::Horizontal;
    float total = 0.0f;
    for (const auto& item : mItems) {
        total += 2.0f * item.borderPx;
        if (item.proportion <= 0.0f) {
            glm::vec2 minSize = item.widget->getMinSize();
            total += horizontal ? minSize.x : minSize.y;
        }
    }
    return total;
}

} // namespace Aello::GUI
