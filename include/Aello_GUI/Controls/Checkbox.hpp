/**
 * @file Checkbox.hpp
 * @author Shodan
 * @brief A toggleable box with a trailing text label
 * @version 0.1
 * @date 2026-08-06
 *
 * @copyright Copyright (c) 2026
 *
 */

#pragma once

#include "Aello_GUI/Core/IWidget.hpp"

#include <Aello/Renderer/Renderables/ScreenQuadRenderable.hpp>
#include <Aello/Renderer/Renderables/TextRenderable.hpp>
#include <Aello/Resource/IFontAsset.hpp>

#include <glm/glm.hpp>

#include <functional>
#include <memory>
#include <string>

namespace Aello::GUI {

class Canvas;

/// @brief A small square box (toggled on click) with a text label to its right
/// @details Toggling never rebuilds any GPU resource - the box and its inner "checked"
///          mark are both built once in onAttach(); onPaint() just decides whether to
///          draw the mark, based on mChecked. This is deliberately different from
///          Panel's/Button's own "rebuild the quad" pattern for state that actually
///          changes a quad's position/size - a checkbox's visual state is only ever
///          "draw this already-built quad, or don't," so there's nothing to rebuild.
class Checkbox : public IWidget {
private:
    static constexpr float kBoxSizePx = 18.0f;
    static constexpr float kLabelGapPx = 8.0f;

    std::shared_ptr<IFontAsset> mFont;
    std::string mLabel;
    bool mChecked;

    glm::vec4 mBoxColor;
    glm::vec4 mHoverColor;
    glm::vec4 mCheckColor;
    glm::vec4 mTextColor;

    std::unique_ptr<RScreenQuad> mBoxQuad;
    std::unique_ptr<RScreenQuad> mCheckQuad;
    std::unique_ptr<RText> mLabelText;

    bool mHovered = false;
    bool mPressed = false;

    std::function<void(bool)> mOnToggle;

    /// @brief Captured in onAttach() - needed by setRect() to rebuild this checkbox's
    ///        box/check/label if moved after it's already attached (see Window::translate())
    Canvas* mCanvas = nullptr;
    IRenderer* mRenderer = nullptr;

    /// @brief (Re)build the box, check mark, and label at this checkbox's current rect -
    ///        shared by onAttach() and setRect()
    void rebuild();

public:
    /// @brief Construct a checkbox
    /// @param font The font to render the label with - must outlive this checkbox
    /// @param label The checkbox's trailing text label
    /// @param checked The initial checked state
    Checkbox(std::shared_ptr<IFontAsset> font, std::string label, bool checked = false);

    /// @brief Get whether this checkbox is currently checked
    /// @return True if checked
    bool isChecked() const {
        return mChecked;
    }

    /// @brief Set the checked state directly, without invoking the onToggle callback
    /// @param checked The new checked state
    void setChecked(bool checked) {
        mChecked = checked;
    }

    /// @brief Set the callback invoked when this checkbox is toggled by a click
    /// @param callback The callback to invoke, given the new checked state
    void setOnToggle(std::function<void(bool)> callback) {
        mOnToggle = std::move(callback);
    }

    glm::vec2 getMinSize() const override;

    /// @brief Reposition this checkbox, rebuilding its box/check/label if already attached
    void setRect(const Rect& rect) override;

    /// @brief Build this checkbox's box, check mark, and label at its current rect
    void onAttach(Canvas& canvas, IRenderer& renderer) override;

    /// @brief Destroy this checkbox's box, check mark, and label
    void onDetach(IRenderer& renderer) override;

    /// @brief Draw the box (and check mark, if checked) and label
    void onPaint(Canvas& canvas, IRenderer& renderer) override;

    /// @brief Track whether the cursor is currently hovering this checkbox
    bool onCursorMove(const glm::vec2& pointPx, const CursorEvent& event, IInputContext& input) override;

    /// @brief Press-and-capture on press; toggle on release only if still inside
    bool onMouseButton(const glm::vec2& pointPx, const MouseButtonEvent& event, IInputContext& input) override;
};

} // namespace Aello::GUI
