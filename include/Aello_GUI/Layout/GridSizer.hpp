/**
 * @file GridSizer.hpp
 * @author Shodan
 * @brief A sizer arranging items into a fixed-size grid of uniform cells
 * @version 0.1
 * @date 2026-08-06
 *
 * @copyright Copyright (c) 2026
 *
 */

#pragma once

#include "Aello_GUI/Layout/ISizer.hpp"

#include <cstdint>
#include <vector>

namespace Aello::GUI {

/// @brief Arranges items left-to-right, top-to-bottom into a grid of uniform-size cells
/// @details Every cell is exactly `availableRect.size / (cols, rows)` minus the item's
///          own border - unlike BoxSizer, there's no per-item proportion (a uniform grid
///          has nothing for a proportion to mean), so add()'s proportion parameter is
///          ignored. If more items are added than `rows * cols`, the extra items still
///          get placed (continuing the same row-major pattern) rather than being
///          silently dropped - they'll simply extend past `availableRect`'s nominal
///          height, which is preferable to losing a widget the caller explicitly added.
/// @ingroup cpp_api
class GridSizer : public ISizer {
private:
    struct Item {
        IWidget* widget;
        float borderPx;
    };

    uint32_t mRows;
    uint32_t mCols;
    std::vector<Item> mItems;

public:
    /// @brief Construct a grid sizer
    /// @param rows Number of rows - only used to compute each cell's height
    ///             (`availableRect.size.y / rows`); see this class's own doc comment for
    ///             what happens if more items are added than `rows * cols`
    /// @param cols Number of columns
    GridSizer(uint32_t rows, uint32_t cols);

    /// @brief Register a widget for this sizer to lay out
    /// @param proportion Ignored - see this class's own doc comment
    void add(IWidget* widget, float proportion = 0.0f, float borderPx = 0.0f) override;
    void layout(const Rect& availableRect) override;
};

} // namespace Aello::GUI
