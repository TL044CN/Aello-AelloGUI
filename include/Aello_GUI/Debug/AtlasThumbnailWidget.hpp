/**
 * @file AtlasThumbnailWidget.hpp
 * @author Shodan
 * @brief Draws one region of a shared, externally-owned atlas texture as a thumbnail
 * @version 0.1
 * @date 2026-08-18
 *
 * @copyright Copyright (c) 2026
 *
 */
#pragma once

#include "Aello_GUI/Core/IWidget.hpp"

#include <Aello/Renderer/Renderables/ScreenQuadRenderable.hpp>
#include <Aello/Renderer/UVRect.hpp>

#include <memory>

namespace Aello::GUI {

/// @brief Draws one UVRect region of a shared pipeline's already-bound atlas texture as a
///        screen-space thumbnail
/// @details Unlike TexturePreviewWidget (which owns its own pipeline and
///          texture), this only draws a fixed region of a pipeline someone
///          else built and keeps alive (see DebugPreviewAtlas) - there's no
///          texture to bind/own here.
class AtlasThumbnailWidget : public IWidget {
private:
    glm::vec2 mPreviewSize;
    std::shared_ptr<IPipeline> mPipeline;
    UVRect mUVRect;
    std::unique_ptr<RScreenQuad> mQuad;
    Canvas* mCanvas = nullptr;
    IRenderer* mRenderer = nullptr;

    /// @brief (Re)build mQuad at this widget's current rect, if attached
    void rebuildQuad();

public:
    /// @param size This widget's fixed size - also its getMinSize()
    /// @param pipeline The shared pipeline to draw with - must already have its atlas
    ///                 texture bound, and must outlive this widget
    /// @param uvRect The region of the pipeline's bound atlas texture to show
    AtlasThumbnailWidget(const glm::vec2& size, std::shared_ptr<IPipeline> pipeline, const UVRect& uvRect);

    glm::vec2 getMinSize() const override {
        return mPreviewSize;
    }

    void setRect(const Rect& rect) override;
    void onAttach(Canvas& canvas, IRenderer& renderer) override;
    void onDetach(IRenderer& renderer) override;
    void onPaint(Canvas& canvas, IRenderer& renderer) override;
};

} // namespace Aello::GUI
