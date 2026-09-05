/**
 * @file TexturePreviewWidget.hpp
 * @author Shodan
 * @brief A widget showing one arbitrary GPU texture as a thumbnail
 * @version 0.1
 * @date 2026-08-17
 *
 * @copyright Copyright (c) 2026
 *
 */
#pragma once

#include "Aello_GUI/Core/IWidget.hpp"

#include <Aello/Renderer/ITexture.hpp>
#include <Aello/Renderer/Renderables/ScreenQuadRenderable.hpp>
#include <Aello/Renderer/UVRect.hpp>

#include <functional>
#include <memory>

namespace Aello::GUI {

/// @brief Draws one texture (or one region of it) as a screen-space thumbnail
/// @details `bindFn` is called once, in onAttach(), with this widget's own
///          dedicated pipeline (see Canvas::createTexturePreviewPipeline()) -
///          it should bind/instantiate whichever texture this preview should
///          show into that pipeline's "dragTexture" slot and return the
///          resulting handle for this widget to keep alive. A null/no-op
///          `bindFn` (or one returning nullptr) is valid - the widget just
///          paints nothing, for a caller that couldn't resolve a texture to
///          preview (e.g. a material with no declared texture binding).
/// @ingroup cpp_api
class TexturePreviewWidget : public IWidget {
public:
    using BindFn = std::function<std::unique_ptr<ITexture>(IPipeline&)>;

private:
    glm::vec2 mPreviewSize;
    BindFn mBindFn;
    UVRect mUVRect;
    std::shared_ptr<IPipeline> mPipeline;
    std::unique_ptr<ITexture> mTexture;
    std::unique_ptr<RScreenQuad> mQuad;
    Canvas* mCanvas = nullptr;
    IRenderer* mRenderer = nullptr;

    /// @brief (Re)build mQuad at this widget's current rect, if attached
    void rebuildQuad();

public:
    /// @param size This widget's fixed size - also its getMinSize(), so a
    ///              sizer can lay it out correctly before it's ever attached
    /// @param bindFn Resolves and binds the texture to preview - see this
    ///                class's own doc comment
    /// @param uvRect Sub-region of the bound texture to show - defaults to
    ///               the whole texture
    explicit TexturePreviewWidget(const glm::vec2& size, BindFn bindFn, const UVRect& uvRect = UVRect::identity());

    glm::vec2 getMinSize() const override {
        return mPreviewSize;
    }

    void setRect(const Rect& rect) override;
    void onAttach(Canvas& canvas, IRenderer& renderer) override;
    void onDetach(IRenderer& renderer) override;
    void onPaint(Canvas& canvas, IRenderer& renderer) override;
};

} // namespace Aello::GUI
