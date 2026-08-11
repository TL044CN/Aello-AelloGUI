/**
 * @file Rect.hpp
 * @author Shodan
 * @brief A pixel-space rectangle, the coordinate unit every widget is laid out in
 * @version 0.1
 * @date 2026-08-06
 *
 * @copyright Copyright (c) 2026
 *
 */

#pragma once

#include <glm/glm.hpp>

namespace Aello::GUI {

/// @brief A pixel-space rectangle - top-left origin, +X right/+Y down, matching both
///        screen pixel coordinates and Vulkan's raw NDC convention (see Canvas, which is
///        the one place this gets converted to NDC for RScreenQuad/RText)
/// @details The engine itself has no such type (every demo layer hand-rolls its own
///          pixel<->NDC math, e.g. PreviewPanelLayer's toNdcCenter/toNdcSize lambdas) -
///          this is the one shared primitive Aello_GUI needed instead of hand-rolling it
///          again in every widget.
struct Rect {
    glm::vec2 position{0.0f, 0.0f}; ///< Top-left corner, in pixels
    glm::vec2 size{0.0f, 0.0f};     ///< Width/height, in pixels

    /// @brief Get this rect's center point, in pixels
    /// @return The center point
    glm::vec2 center() const {
        return position + size * 0.5f;
    }

    /// @brief Check whether a pixel-space point falls within this rect
    /// @param point The point to test, in the same pixel space as this rect
    /// @return True if the point is inside this rect (edges inclusive)
    bool contains(const glm::vec2& point) const {
        return point.x >= position.x && point.x <= position.x + size.x && point.y >= position.y &&
               point.y <= position.y + size.y;
    }
};

} // namespace Aello::GUI
