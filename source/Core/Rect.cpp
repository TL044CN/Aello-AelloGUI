/**
 * @file Rect.cpp
 * @author Shodan
 * @brief A pixel-space rectangle, the coordinate unit every widget is laid out in
 * @version 0.1
 * @date 2026-08-18
 *
 * @copyright Copyright (c) 2026
 *
 */

#include "Aello_GUI/Core/Rect.hpp"

namespace Aello::GUI {

glm::vec2 Rect::center() const {
    return position + size * 0.5f;
}

bool Rect::contains(const glm::vec2& point) const {
    return point.x >= position.x && point.x <= position.x + size.x && point.y >= position.y &&
           point.y <= position.y + size.y;
}

} // namespace Aello::GUI
