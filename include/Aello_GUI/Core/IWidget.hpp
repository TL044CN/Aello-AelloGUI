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

/// @brief Base interface for every retained-mode GUI widget (controls, containers,
///        windows alike)
/// @details Mirrors Aello::ILayer's own shape deliberately - a pixel-space bounding
///          Rect (see Rect.hpp, the pixel<->NDC conversion primitive the engine itself
///          doesn't provide), owned children, and the same input-hook signatures - so
///          the dispatch conventions a consumer of Aello already knows (return true to
///          consume, reverse/topmost-first order) carry over unchanged to the widget
///          tree. Position-bearing input hooks take the current cursor position
///          explicitly (rather than reading it off the event) because
///          Aello::MouseButtonEvent carries no position of its own - GUILayer is
///          responsible for caching the last Aello::CursorEvent position and passing it
///          down, the same way Aello::ILayer's own default input handlers cache it for
///          their camera controller. onCursorMove/onMouseButton/onMouseScroll all default
///          to dispatching to children front-to-back (last-added first), stopping at the
///          first that consumes the event.
class IWidget {
protected:
    Rect mRect;
    IWidget* mParent = nullptr; ///< Non-owning; null for a top-level (root) widget
    std::vector<std::unique_ptr<IWidget>> mChildren;

    bool mVisible = true;
    bool mEnabled = true;

public:
    /// @brief Construct a new IWidget object
    IWidget() = default;

    /// @brief Virtual destructor for IWidget
    virtual ~IWidget() = default;

    /// @brief Add a child widget, taking ownership of it
    /// @details Children paint back-to-front in insertion order, and are hit-tested
    ///          front-to-back (last-added first) - so a later sibling visually overlaps,
    ///          and also wins, an earlier one, matching Application::onEvent's own
    ///          "reverse order, first consumer wins" convention for layers.
    /// @param child The child widget to add
    /// @return Non-owning pointer to the added child, for the caller to keep around
    IWidget* addChild(std::unique_ptr<IWidget> child) {
        child->mParent = this;
        IWidget* ptr = child.get();
        mChildren.push_back(std::move(child));
        return ptr;
    }

    /// @brief Get this widget's parent
    /// @return The parent widget, or nullptr if this is a top-level (root) widget
    IWidget* getParent() const {
        return mParent;
    }

    /// @brief Get this widget's pixel-space bounding rect
    /// @return The bounding rect
    const Rect& getRect() const {
        return mRect;
    }

    /// @brief Set this widget's pixel-space bounding rect
    /// @details Virtual so a widget owning GPU-side geometry built from its rect (e.g.
    ///          Panel's background quad) can rebuild that geometry when moved/resized
    ///          after having already attached - see Panel::setRect() for the pattern.
    ///          The base implementation just stores the rect; a plain leaf widget with no
    ///          rect-derived GPU resources of its own never needs to override this.
    /// @param rect The new bounding rect
    virtual void setRect(const Rect& rect) {
        mRect = rect;
    }

    /// @brief Shift this widget's rect by a pixel-space delta, and recursively shift
    ///        every descendant by the same delta
    /// @details Calls (the possibly-overridden) setRect() on this widget AND every
    ///          descendant - not just this one - so a container's whole subtree moves
    ///          together, each widget rebuilding whatever rect-derived GPU resources it
    ///          owns (see setRect()'s own doc comment). This is what makes dragging a
    ///          Window take its content children with it, rather than only moving the
    ///          window's own chrome.
    ///
    ///          Virtual so a composite widget whose own setRect() already repositions
    ///          its children itself (e.g. NumberInput, which lays its TextInput/+/-
    ///          Button children out from its own rect rather than through addChild()+
    ///          ISizer) can override this to skip the generic per-child recursion below -
    ///          without that override, such a widget's children would be shifted twice:
    ///          once by their parent's own setRect()-driven layout, once more by this
    ///          method recursing into them independently afterward.
    /// @param deltaPx The offset to shift by, in pixels
    virtual void translate(const glm::vec2& deltaPx) {
        setRect(Rect{mRect.position + deltaPx, mRect.size});
        for (auto& child : mChildren)
            child->translate(deltaPx);
    }

    /// @brief Get this widget's minimum size, for a parent's ISizer to lay out with
    /// @details The base implementation returns the widget's current size, i.e. "however
    ///          it was last explicitly sized" - correct as-is for a widget with a fixed,
    ///          caller-chosen size; a content-driven control (e.g. a future Button that
    ///          sizes itself to its label) would override this instead.
    /// @return The minimum pixel size this widget should be laid out at
    virtual glm::vec2 getMinSize() const {
        return mRect.size;
    }

    /// @brief Set whether this widget is visible
    /// @details An invisible widget is skipped by onPaint() and never hit-tests true, but
    ///          still receives onAttach()/onDetach()/onUpdate() - matching
    ///          Aello::ILayer::setActive()'s own "still current, just not drawn/hit"
    ///          semantics for an inactive layer.
    /// @param visible Whether this widget should be visible
    void setVisible(bool visible) {
        mVisible = visible;
    }

    /// @brief Get whether this widget is visible
    /// @return True if visible (the default)
    bool isVisible() const {
        return mVisible;
    }

    /// @brief Set whether this widget accepts input
    /// @param enabled Whether this widget should accept input
    void setEnabled(bool enabled) {
        mEnabled = enabled;
    }

    /// @brief Get whether this widget accepts input
    /// @return True if enabled (the default)
    bool isEnabled() const {
        return mEnabled;
    }

    /// @brief Check whether a pixel-space point falls within this widget
    /// @details Overridable for a widget whose interactive area isn't its plain
    ///          rectangular bounds (e.g. a future rounded/irregular control) - the
    ///          default is a plain Rect::contains() test, gated on visibility.
    /// @param point The point to test, in the same pixel space as getRect()
    /// @return True if the point hits this widget
    virtual bool hitTest(const glm::vec2& point) const {
        return mVisible && mRect.contains(point);
    }

    /// @brief Create this widget's (and every descendant's) GPU-side resources
    /// @param canvas The shared drawing/pipeline resources this widget paints with
    /// @param renderer The renderer to create resources against
    virtual void onAttach(Canvas& canvas, IRenderer& renderer);

    /// @brief Destroy this widget's (and every descendant's) GPU-side resources
    /// @param renderer The renderer to destroy resources against
    virtual void onDetach(IRenderer& renderer);

    /// @brief Update this widget (and every descendant) - e.g. caret blink timers
    /// @param deltaTime Time elapsed since the last update, in seconds
    virtual void onUpdate(float deltaTime);

    /// @brief Whether this widget wants an offscreen appearance-capture pass performed
    ///        this frame (see performFreezeCapture())
    /// @details Default: false. Mirrors Aello::ILayer::onShadowPass()'s default no-op -
    ///          only Aello::GUI::Window overrides this, to freeze its appearance into a
    ///          texture at the start of a drag so the real subtree doesn't need to
    ///          rebuild its GPU geometry every drag-move frame (see Window's own doc
    ///          comment). GUILayer::onShadowPass() polls this once per frame via
    ///          forEachCaptureRequest() below, at the one point in the frame an
    ///          offscreen pass can actually be recorded (see IRenderer::
    ///          beginOffscreenPass()'s own doc comment on frame-timing constraints).
    /// @return True if performFreezeCapture() should be called this frame
    virtual bool needsFreezeCapture() const {
        return false;
    }

    /// @brief Perform the offscreen appearance-capture this widget requested via
    ///        needsFreezeCapture()
    /// @details Default: no-op. Only ever called when needsFreezeCapture() just
    ///          returned true, from GUILayer::onShadowPass() (i.e. after this frame's
    ///          onUpdate() pass, before beginMainPass()) - see Window::
    ///          performFreezeCapture() for the concrete implementation.
    /// @param canvas This widget tree's shared drawing/pipeline resources
    /// @param renderer The renderer to record the offscreen pass against
    virtual void performFreezeCapture(Canvas& canvas, IRenderer& renderer) {}

    /// @brief Call `visit` for this widget and every descendant currently requesting a
    ///        freeze-capture pass (see needsFreezeCapture())
    /// @details Needs protected mChildren access, so GUILayer::onShadowPass() can drive
    ///          capture requests across the whole tree without IWidget exposing its
    ///          child list publicly.
    /// @param visit Called once per widget currently requesting a capture
    void forEachCaptureRequest(const std::function<void(IWidget&)>& visit) {
        if (needsFreezeCapture()) visit(*this);
        for (auto& child : mChildren) child->forEachCaptureRequest(visit);
    }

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

    /// @brief Whether this widget can hold keyboard focus (see IInputContext::requestFocus())
    /// @details Default: false. A widget wanting keyboard input (e.g. a text input)
    ///          overrides this to return true, and calls
    ///          IInputContext::requestFocus(this) from its own onMouseButton() when
    ///          clicked - acceptsFocus() itself doesn't grant focus, it's only consulted
    ///          by whatever decides to try (nothing in Aello_GUI currently enforces it
    ///          before calling requestFocus(), so this is advisory for now, not a hard
    ///          gate).
    /// @return True if this widget can hold keyboard focus
    virtual bool acceptsFocus() const {
        return false;
    }

    /// @brief Called when this widget gains keyboard focus
    /// @details Default: no-op.
    virtual void onFocusGained() {}

    /// @brief Called when this widget loses keyboard focus (something else took it, or
    ///        IInputContext::clearFocus() was called - e.g. a click outside this widget)
    /// @details Default: no-op.
    virtual void onFocusLost() {}
};

} // namespace Aello::GUI
