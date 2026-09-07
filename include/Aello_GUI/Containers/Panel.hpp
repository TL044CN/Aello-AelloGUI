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

/// @brief A rectangular container with a solid background, optionally laid out by an
///        ISizer
/// @details Sizer layout happens once in onAttach(). Calling setRect() after attach
///          rebuilds the background but does NOT re-run layout. Use IWidget::translate()
///          to reposition without resizing.
/// @ingroup cpp_api
class Panel : public IWidget {
private:
    glm::vec4 mBackgroundColor;
    std::unique_ptr<RScreenQuad> mBackgroundQuad;
    std::unique_ptr<ISizer> mSizer;

protected:
    Canvas* mCanvas = nullptr;      ///< Captured in onAttach(), used by setRect()
    IRenderer* mRenderer = nullptr; ///< Captured in onAttach(), used by setRect()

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

    /// @brief Set the sizer that lays out this panel's children
    /// @details Takes effect only at the next onAttach().
    /// @param sizer The sizer to use
    void setSizer(std::unique_ptr<ISizer> sizer);

    /// @brief Get this panel's sizer
    /// @return The sizer, or null if none is set
    ISizer* getSizer() const;

    /// @brief Get the panel's background color
    /// @return The background color (RGBA)
    const glm::vec4& getBackgroundColor() const;

    /// @brief Get the area available for child layout
    /// @details Default is the panel's whole rect. Override to exclude regions (for
    ///          example, Window excludes its title bar).
    /// @return The content area, in the same pixel space as getRect()
    virtual Rect getContentRect() const;

    /// @brief Rebuild the background quad after resizing
    void setRect(const Rect& rect) override;

    /// @brief Build this panel's background quad and lay out children
    void onAttach(Canvas& canvas, IRenderer& renderer) override;

    /// @brief Destroy this panel's background quad and detach children
    void onDetach(IRenderer& renderer) override;

    /// @brief Paint this panel's background and its children
    void onPaint(Canvas& canvas, IRenderer& renderer) override;
};

} // namespace Aello::GUI
