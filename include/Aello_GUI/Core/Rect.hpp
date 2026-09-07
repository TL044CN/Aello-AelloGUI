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

/// @brief A pixel-space rectangle (top-left origin, +X right, +Y down)
/// @ingroup cpp_api
struct Rect {
    glm::vec2 position{0.0f, 0.0f}; ///< Top-left corner, in pixels
    glm::vec2 size{0.0f, 0.0f};     ///< Width/height, in pixels

    /// @brief Get this rect's center point, in pixels
    /// @return The center point
    glm::vec2 center() const;

    /// @brief Check whether a pixel-space point falls within this rect
    /// @param point The point to test, in the same pixel space as this rect
    /// @return True if the point is inside this rect (edges inclusive)
    bool contains(const glm::vec2& point) const;
};

} // namespace Aello::GUI
