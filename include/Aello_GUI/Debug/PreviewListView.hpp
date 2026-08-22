/**
 * @file PreviewListView.hpp
 * @author Shodan
 * @brief A scrollable, fixed-height list of texture preview rows
 * @version 0.1
 * @date 2026-08-17
 *
 * @copyright Copyright (c) 2026
 *
 */
#pragma once

#include "Aello_GUI/Containers/Panel.hpp"
#include "Aello_GUI/Controls/ScrollBar.hpp"
#include "Aello_GUI/Debug/DebugPreviewAtlas.hpp"

#include <Aello/Renderer/UVRect.hpp>
#include <Aello/Resource/IFontAsset.hpp>

#include <cstddef>
#include <functional>
#include <memory>
#include <string>
#include <vector>

namespace Aello::GUI {

/// @brief A fixed pool of [thumbnail][label] rows plus a ScrollBar, showing a
///        scrollable window over `entries` - the thumbnail analog of
///        DebugListView
/// @details Unlike DebugListView (which just re-`setText()`s recycled Label
///          rows), a thumbnail's pixels live in a shared DebugPreviewAtlas -
///          every row draws through the SAME pipeline (passed in as
///          `atlasHandle`), each selecting a different UVRect, so rebuilding
///          a slot only ever rebuilds a quad, never a pipeline/texture.
class PreviewListView : public Panel {
public:
    /// @brief One row's worth of preview data
    struct Entry {
        UVRect uvRect = UVRect::identity(); ///< This row's region within atlasHandle's texture
        /// @brief The region's own aspect-correct footprint - drawn at this size,
        ///        centered within the row's fixed preview box, instead of stretched
        ///        to fill it. Zero (default) falls back to the preview box itself.
        glm::vec2 renderSize = glm::vec2(0.0f);
        std::string caption;

        /// @brief Fired when this row is clicked (press, then release still inside) - unset
        ///        (default) means the row simply isn't clickable
        std::function<void()> onClick;
    };

private:
    struct Slot {
        Panel* row = nullptr; ///< Non-owning - owned by Panel::mChildren
        std::size_t entryIndex = static_cast<std::size_t>(-1);
    };

    static constexpr float kRowBorderPx = 4.0f;
    static constexpr float kScrollBarWidthPx = 14.0f;

    std::shared_ptr<IFontAsset> mFont;
    glm::vec2 mPreviewSize;
    std::vector<Entry> mEntries;
    std::vector<Slot> mSlots;
    ScrollBar* mScrollBar = nullptr;
    float mRowWidthPx = 0.0f;

    /// @brief The shared pipeline/texture every row's AtlasThumbnailWidget draws with - kept
    ///        alive here for as long as this view (and therefore any row drawing with it) is
    DebugPreviewAtlasHandle mAtlasHandle;

    /// @brief Rebuild whichever slots' entryIndex no longer matches what the
    ///        current scroll position wants them to show
    void refreshSlots();

    /// @brief Tear down slot `slotIndex`'s current row (if any) and, if
    ///        `entryIndex` is in range, build a fresh one for mEntries[entryIndex]
    void rebuildSlot(std::size_t slotIndex, std::size_t entryIndex);

public:
    /// @param rect This view's own rect - visible row count is derived from
    ///             its height and `previewSize`
    /// @param previewSize Every row's thumbnail size
    /// @param entries Every previewable item, in order
    /// @param atlasHandle The shared pipeline/texture every row draws with - see
    ///                    DebugPreviewAtlas::build()
    PreviewListView(std::shared_ptr<IFontAsset> font, const Rect& rect, const glm::vec2& previewSize,
                    std::vector<Entry> entries, DebugPreviewAtlasHandle atlasHandle);

    void onAttach(Canvas& canvas, IRenderer& renderer) override;

    /// @brief Refreshes visible slots, but only while this view and every
    ///        ancestor is visible - see DebugListView::onUpdate()'s own doc
    ///        comment for why
    void onUpdate(float deltaTime) override;

    /// @brief Scroll the list when the wheel is used anywhere over it, not just while
    ///        precisely over the (narrow) ScrollBar's own track
    /// @details The default tree-dispatch (IWidget::onMouseScroll()) would only forward
    ///          to mScrollBar if `pointPx` already falls inside its own thin rect - this
    ///          overrides that so hovering any row scrolls the list, matching how a
    ///          scrollable list is expected to behave.
    bool onMouseScroll(const glm::vec2& pointPx, const MouseScrollEvent& event, IInputContext& input) override;
};

} // namespace Aello::GUI
