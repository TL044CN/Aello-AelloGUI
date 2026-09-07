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

/// @brief A toggleable square box with a trailing text label.
/// @ingroup cpp_api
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

    Canvas* mCanvas = nullptr;
    IRenderer* mRenderer = nullptr;

    void rebuild();

public:
    /// @brief Construct a checkbox.
    /// @param font The font to render the label; must outlive this checkbox
    /// @param label The checkbox's trailing text label
    /// @param checked The initial checked state
    Checkbox(std::shared_ptr<IFontAsset> font, std::string label, bool checked = false);

    bool isChecked() const;

    /// @brief Set the checked state without invoking the toggle callback.
    void setChecked(bool checked);

    /// @brief Set the callback invoked when this checkbox is toggled.
    void setOnToggle(std::function<void(bool)> callback);

    glm::vec2 getMinSize() const override;

    void setRect(const Rect& rect) override;

    void onAttach(Canvas& canvas, IRenderer& renderer) override;

    void onDetach(IRenderer& renderer) override;

    void onPaint(Canvas& canvas, IRenderer& renderer) override;

    bool onCursorMove(const glm::vec2& pointPx, const CursorEvent& event, IInputContext& input) override;

    bool onMouseButton(const glm::vec2& pointPx, const MouseButtonEvent& event, IInputContext& input) override;
};

} // namespace Aello::GUI
