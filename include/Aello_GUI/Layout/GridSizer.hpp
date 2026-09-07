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

/// @brief Arranges items in a uniform grid (rows x columns)
/// @details Cells are uniform size. The proportion parameter in add() is ignored.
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
