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
};

} // namespace Aello::GUI
