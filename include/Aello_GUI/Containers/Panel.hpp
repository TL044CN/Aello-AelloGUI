/**
 * @file Panel.hpp
 * @author Shodan
 * @brief A plain rectangular container widget with a solid background
 * @version 0.1
 * @date 2026-08-06
 *
 * @copyright Copyright (c) 2026
 *
 */

#pragma once

#include "Aello_GUI/Core/IWidget.hpp"
#include "Aello_GUI/Layout/ISizer.hpp"

#include <Aello/Renderer/Renderables/ScreenQuadRenderable.hpp>

#include <glm/glm.hpp>

#include <memory>

namespace Aello::GUI {

class Canvas;

/// @brief A plain rectangular container: a solid-colored background quad, plus whatever
///        children are added via addChild(), optionally arranged by an ISizer
/// @details The base container every other container (e.g. Window, which is this plus a
///          title bar/drag handling) builds on.
///
///          setRect() rebuilds the background quad in place (destroy + recreate, the
///          same "rebuild, don't mutate" pattern Aello::RText::setText() uses for its own
///          glyph quads) so a container can still be repositioned/resized after it's
///          already attached. This does NOT re-run this panel's sizer, though: sizer
///          layout only happens once, in onAttach(), before children build their own GPU
///          resources at whatever rect that computed for them - so calling setRect()
///          directly with a genuinely different SIZE on an already-attached Panel that
///          has both a sizer AND sizer-managed children moves the panel's own background
///          but leaves those children exactly where they were (re-running layout() on
///          every resize, and rebuilding whatever it repositions, is left for whenever a
///          concrete widget actually needs resizing - nothing does yet, only moving).
///
///          Pure repositioning (same size, different place - e.g. Window's title-bar
///          drag) is a different story: see IWidget::translate(), which shifts every
///          descendant's rect by the same delta and lets each one rebuild itself - since
///          a plain shift preserves every child's position RELATIVE to this panel, it
///          needs no sizer re-layout to stay correct, unlike an actual resize would.
class Panel : public IWidget {
private:
    glm::vec4 mBackgroundColor;
    std::unique_ptr<RScreenQuad> mBackgroundQuad;
    std::unique_ptr<ISizer> mSizer;

protected:
    /// @brief Captured in onAttach() - needed by setRect() to rebuild the background
    ///        quad if this panel is moved/resized after it's already attached. Protected
    ///        so a subclass with GPU resources of its own derived from this panel's rect
    ///        (e.g. Window's title bar) can reuse the same captured pointers instead of
    ///        capturing its own copies.
    Canvas* mCanvas = nullptr;
    IRenderer* mRenderer = nullptr;

public:
    /// @brief Construct a panel
    /// @param backgroundColor The panel's solid background color (RGBA)
    explicit Panel(const glm::vec4& backgroundColor = glm::vec4(0.1f, 0.1f, 0.1f, 1.0f));

    using IWidget::addChild;

    /// @brief Add a child widget, also registering it with this panel's sizer (if any)
    /// @param child The child widget to add
    /// @param proportion Forwarded to ISizer::add() - meaningless if this panel has no
    ///                   sizer set
    /// @param borderPx Forwarded to ISizer::add()
    /// @return Non-owning pointer to the added child
    IWidget* addChild(std::unique_ptr<IWidget> child, float proportion, float borderPx = 0.0f);

    /// @brief Set the sizer that lays out this panel's sizer-registered children
    /// @details Only takes effect at the next onAttach() (see this class's own doc
    ///          comment) - setting it after this panel has already attached does nothing
    ///          until the next attach.
    /// @param sizer The sizer to use
    void setSizer(std::unique_ptr<ISizer> sizer) {
        mSizer = std::move(sizer);
    }

    /// @brief Get this panel's sizer
    /// @return The sizer, or nullptr if none is set
    ISizer* getSizer() const {
        return mSizer.get();
    }

    /// @brief Get the panel's background color
    /// @return The background color (RGBA)
    const glm::vec4& getBackgroundColor() const {
        return mBackgroundColor;
    }

    /// @brief Get the area this panel's sizer lays sizer-registered children out
    ///        within, and a caller positioning children manually should treat as
    ///        "inside" this panel
    /// @details The base implementation is the panel's whole rect; Window overrides this
    ///          to exclude its title bar strip.
    /// @return The content area, in the same absolute pixel space as getRect()
    virtual Rect getContentRect() const {
        return mRect;
    }

    /// @brief Reposition/resize this panel, rebuilding its background quad if already attached
    void setRect(const Rect& rect) override;

    /// @brief Lay out sizer-registered children, build this panel's background quad,
    ///        then attach children
    void onAttach(Canvas& canvas, IRenderer& renderer) override;

    /// @brief Destroy this panel's background quad and detach children
    void onDetach(IRenderer& renderer) override;

    /// @brief Draw this panel's background, then paint its children on top
    void onPaint(Canvas& canvas, IRenderer& renderer) override;
};

} // namespace Aello::GUI
