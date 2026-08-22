/**
 * @file DebugListView.hpp
 * @author Shodan
 * @brief A scrollable, polled list of text rows - the building block the F2
 *        debug menu's inspector windows are built from
 * @version 0.1
 * @date 2026-08-17
 *
 * @copyright Copyright (c) 2026
 *
 */
#pragma once

#include "Aello_GUI/Containers/Panel.hpp"
#include "Aello_GUI/Controls/Label.hpp"
#include "Aello_GUI/Controls/ScrollBar.hpp"

#include <Aello/Resource/IFontAsset.hpp>

#include <cstddef>
#include <functional>
#include <memory>
#include <string>
#include <vector>

namespace Aello::GUI {

/// @brief A fixed pool of Label rows plus vertical/horizontal ScrollBars,
///        re-reading `snapshot` every visible frame - the "virtualized row
///        pool" pattern ScrollBar's own doc comment names, written once for
///        the F2 debug menu's inspector windows to share
/// @details `snapshot` returns the full current item list in one call, taken
///          once per refresh, so a source that changes between calls (e.g.
///          Logger gaining a new entry) can't desync the row count from what
///          each row displays.
///
///          A row too wide for this view scrolls horizontally (one shared
///          offset for every visible row) rather than losing text to
///          truncation, truncating with "..." only once scrolled to a
///          line's own true end and it's still too long.
class DebugListView : public Panel {
private:
    static constexpr float kRowHeightPx = 18.0f;
    static constexpr float kScrollBarThicknessPx = 14.0f;

    std::shared_ptr<IFontAsset> mFont;
    std::function<std::vector<std::string>()> mSnapshot;
    std::vector<Label*> mRows;                 ///< Non-owning - owned by Panel::mChildren
    ScrollBar* mVerticalScrollBar = nullptr;   ///< Non-owning
    ScrollBar* mHorizontalScrollBar = nullptr; ///< Non-owning, docked along the bottom
    float mRowWidthPx = 0.0f;

    /// @brief Re-fetch mSnapshot() and update the row pool/scrollbars
    void refreshRows();

    /// @brief Truncate `text` with a trailing "..." if it's still wider than
    ///        mRowWidthPx (measured via Canvas::measureTextWidth())
    std::string truncate(const std::string& text) const;

    /// @brief The portion of `text` starting `offsetPx` pixels in, still
    ///        truncated if what remains is itself too wide
    std::string applyHorizontalScroll(const std::string& text, float offsetPx) const;

public:
    /// @param rect This view's own rect - row count is derived from its height
    /// @param snapshot Returns every current item, one string per row, in order
    DebugListView(std::shared_ptr<IFontAsset> font, const Rect& rect,
                  std::function<std::vector<std::string>()> snapshot);

    /// @brief Refreshes the visible rows, but only while this view and every
    ///        ancestor is visible - onUpdate() runs even while hidden (see
    ///        IWidget::onUpdate()'s own doc comment), so this walks the
    ///        parent chain itself rather than polling a closed debug window
    void onUpdate(float deltaTime) override;

    /// @brief Scroll vertically when the wheel is used anywhere over this view, not
    ///        just while precisely over mVerticalScrollBar's own (narrow) track - see
    ///        PreviewListView::onMouseScroll()'s own doc comment for the same fix there
    bool onMouseScroll(const glm::vec2& pointPx, const MouseScrollEvent& event, IInputContext& input) override;
};

} // namespace Aello::GUI
