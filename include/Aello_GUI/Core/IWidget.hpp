/**
 * @file IWidget.hpp
 * @author Shodan
 * @brief Base interface for every Aello_GUI widget
 * @version 0.1
 * @date 2026-08-06
 *
 * @copyright Copyright (c) 2026
 *
 */

#pragma once

#include "Aello_GUI/Core/IInputContext.hpp"
#include "Aello_GUI/Core/Rect.hpp"

#include <Aello/Event/CharEvent.hpp>
#include <Aello/Event/CursorEvent.hpp>
#include <Aello/Event/KeyboardEvent.hpp>
#include <Aello/Event/MouseButtonEvent.hpp>
#include <Aello/Event/MouseScrollEvent.hpp>
#include <Aello/Renderer/Renderer_fwd.hpp>

#include <glm/glm.hpp>

#include <functional>
#include <memory>
#include <vector>

namespace Aello::GUI {

class Canvas;

/// @brief Base interface for every retained-mode GUI widget
/// @details Position-bearing input hooks take the cursor position explicitly because
///          Aello::MouseButtonEvent carries no position. Dispatch order is front-to-back
///          (last-added first), stopping at the first handler that consumes the event.
/// @ingroup cpp_api
class IWidget {
protected:
    Rect mRect;
    IWidget* mParent = nullptr; ///< Non-owning; null for a top-level (root) widget
    std::vector<std::unique_ptr<IWidget>> mChildren;

    bool mVisible = true;
    bool mEnabled = true;

public:
    IWidget() = default;

    virtual ~IWidget() = default;

    /// @brief Add a child widget, taking ownership of it
    /// @details Children paint back-to-front in insertion order and are hit-tested
    ///          front-to-back (last-added first). A later sibling visually overlaps and
    ///          also consumes input before an earlier sibling.
    /// @param child The child widget to add
    /// @return Non-owning pointer to the added child
    IWidget* addChild(std::unique_ptr<IWidget> child);

    /// @brief Get this widget's parent
    /// @return The parent widget, or null if this is a top-level widget
    IWidget* getParent() const;

    /// @brief Get this widget's pixel-space bounding rect
    /// @return The bounding rect
    const Rect& getRect() const;

    /// @brief Set this widget's pixel-space bounding rect
    /// @details Virtual so a widget owning GPU-side geometry built from its rect can
    ///          rebuild when moved or resized. A widget with no GPU resources never
    ///          needs to override this.
    /// @param rect The new bounding rect
    virtual void setRect(const Rect& rect);

    /// @brief Shift this widget's rect by a pixel-space delta and every descendant by
    ///        the same delta
    /// @details Calls setRect() on this widget and every descendant, so the whole subtree
    ///          moves together. A composite widget whose setRect() already repositions
    ///          children can override this to avoid shifting children twice.
    /// @param deltaPx The offset to shift by, in pixels
    virtual void translate(const glm::vec2& deltaPx);

    /// @brief Get this widget's minimum size for layout
    /// @details The base implementation returns the widget's current size. A content-driven
    ///          control (for example, a Button that sizes itself to its label) can override this.
    /// @return The minimum pixel size this widget requires
    virtual glm::vec2 getMinSize() const;

    /// @brief Set whether this widget is visible
    /// @details An invisible widget is not painted and never hits input, but still
    ///          receives onAttach(), onDetach(), and onUpdate().
    /// @param visible Whether this widget should be visible
    void setVisible(bool visible);

    /// @brief Get whether this widget is visible
    /// @return True if visible, false if not
    bool isVisible() const;

    /// @brief Set whether this widget accepts input
    /// @param enabled Whether this widget should accept input
    void setEnabled(bool enabled);

    /// @brief Get whether this widget accepts input
    /// @return True if enabled, false if not
    bool isEnabled() const;

    /// @brief Check whether a pixel-space point falls within this widget
    /// @details Default is a Rect::contains() test, gated on visibility. Override for
    ///          a widget whose interactive area is not rectangular.
    /// @param point The point to test, in the same pixel space as getRect()
    /// @return True if the point hits this widget
    virtual bool hitTest(const glm::vec2& point) const;

    /// @brief Create this widget and every descendant's GPU-side resources
    /// @param canvas The shared drawing and pipeline resources
    /// @param renderer The renderer to create resources against
    virtual void onAttach(Canvas& canvas, IRenderer& renderer);

    /// @brief Destroy this widget and every descendant's GPU-side resources
    /// @param renderer The renderer to destroy resources against
    virtual void onDetach(IRenderer& renderer);

    /// @brief Update this widget (and every descendant) - e.g. caret blink timers
    /// @param deltaTime Time elapsed since the last update, in seconds
    virtual void onUpdate(float deltaTime);

    /// @brief Whether this widget wants an offscreen appearance-capture pass this frame
    /// @details Default: false. Override to request a freeze-capture for optimization
    ///          (for example, Window freezes its appearance into a texture at the start
    ///          of a drag).
    /// @return True if performFreezeCapture() should be called this frame
    virtual bool needsFreezeCapture() const;

    /// @brief Perform the offscreen appearance-capture this widget requested
    /// @details Default: no-op. Only called after onUpdate() and before the main render
    ///          pass, when needsFreezeCapture() returned true.
    /// @param canvas The shared drawing and pipeline resources
    /// @param renderer The renderer to record the offscreen pass against
    virtual void performFreezeCapture(Canvas& canvas, IRenderer& renderer);

    /// @brief Call `visit` for this widget and every descendant currently requesting a
    ///        freeze-capture pass (see needsFreezeCapture())
    /// @details Needs protected mChildren access, so GUILayer::onOffscreenPass() can drive
    ///          capture requests across the whole tree without IWidget exposing its
    ///          child list publicly.
    /// @param visit Called once per widget currently requesting a capture
    void forEachCaptureRequest(const std::function<void(IWidget&)>& visit);

    /// @brief Paint this widget (and every descendant), back-to-front
    /// @param canvas The shared drawing/pipeline resources to paint with
    /// @param renderer The renderer to bind/unbind pipelines against (see
    ///                 Aello::IPipeline::bind()/unbind()), same as any other renderable
    virtual void onPaint(Canvas& canvas, IRenderer& renderer);

    /// @brief Handle cursor movement
    /// @param pointPx The current cursor position, in this widget's pixel space
    /// @param event The cursor event
    /// @param input Lets an overriding widget request/release mouse capture (see
    ///              IInputContext) - unused by the default implementation
    /// @return True if the event was consumed
    virtual bool onCursorMove(const glm::vec2& pointPx, const CursorEvent& event, IInputContext& input);

    /// @brief Handle a mouse button press/release
    /// @param pointPx The current cursor position, in this widget's pixel space (see
    ///                this class's own doc comment for why this isn't read off the event)
    /// @param event The mouse button event
    /// @param input Lets an overriding widget request/release mouse capture (see
    ///              IInputContext) - unused by the default implementation
    /// @return True if the event was consumed
    virtual bool onMouseButton(const glm::vec2& pointPx, const MouseButtonEvent& event, IInputContext& input);

    /// @brief Handle a mouse scroll
    /// @param pointPx The current cursor position, in this widget's pixel space
    /// @param event The mouse scroll event
    /// @param input Lets an overriding widget request/release mouse capture (see
    ///              IInputContext) - unused by the default implementation
    /// @return True if the event was consumed
    virtual bool onMouseScroll(const glm::vec2& pointPx, const MouseScrollEvent& event, IInputContext& input);

    /// @brief Handle a keyboard key press/release
    /// @details Default: does nothing and never consumes. Only ever called on the
    ///          currently-focused widget (see acceptsFocus()) - GUILayer routes
    ///          Aello::KeyboardEvent directly to it, not through tree dispatch.
    /// @param event The keyboard event
    /// @return True if the event was consumed
    virtual bool onKeyboard(const KeyboardEvent& event);

    /// @brief Handle typed character input
    /// @details Default: does nothing and never consumes - see onKeyboard()'s own doc
    ///          comment (the same "only the focused widget" routing applies here too).
    /// @param event The character event
    /// @return True if the event was consumed
    virtual bool onChar(const CharEvent& event);

    /// @brief Whether this widget can hold keyboard focus
    /// @details Default: false. A text input or similar widget overrides this to return
    ///          true and calls IInputContext::requestFocus(this) from onMouseButton().
    /// @return True if this widget can hold keyboard focus
    virtual bool acceptsFocus() const;

    virtual void onFocusGained();

    /// @brief Called when this widget loses keyboard focus
    virtual void onFocusLost();
};

} // namespace Aello::GUI
