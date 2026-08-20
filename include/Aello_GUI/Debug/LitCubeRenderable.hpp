/**
 * @file LitCubeRenderable.hpp
 * @author Shodan
 * @brief An axis-aligned cube with per-face normals, textured and lit via a Material -
 *        local to AssetPreviewLayer's Object3D preview, not a general-purpose engine
 *        Renderable (see AelloEngine's own examples/ for the reference version this mirrors)
 * @version 0.1
 * @date 2026-08-20
 *
 * @copyright Copyright (c) 2026
 *
 */
#pragma once

#include <Aello/Renderer/BoundingSphere.hpp>
#include <Aello/Renderer/IRenderable.hpp>
#include <Aello/Renderer/PipelineDesc.hpp>
#include <Aello/Renderer/UVRect.hpp>
#include <Aello/Renderer/VertexBuffer.hpp>

#include <glm/glm.hpp>

#include <cstdint>
#include <memory>

namespace Aello::GUI {

/// @brief A simple axis-aligned cube with per-face flat normals, textured and lit via a Material
class RLitCube : public IRenderable {
private:
    std::unique_ptr<VertexBuffer> mVertexBuffer;
    std::unique_ptr<VertexBuffer> mShadowVertexBuffer;
    IPipeline* mShadowCastPipeline = nullptr;
    ResolvedPipelineDesc mPipelineDesc;
    glm::vec3 mCenter;
    float mSize;
    UVRect mSideUVRect;
    UVRect mTopUVRect;
    UVRect mBottomUVRect;
    float mYawRadians;
    uint32_t mTileRepeatX;
    uint32_t mTileRepeatY;
    glm::mat4 mWorldMatrix;

public:
    /// @brief Construct a lit cube
    /// @param pipelineDesc Pipeline descriptor to draw with (from a Material's instantiated pipeline)
    /// @param center World-space center of the cube
    /// @param size World-space edge length
    /// @param sideUVRect UV sub-rect for the four side faces (+-X, +-Z)
    /// @param topUVRect UV sub-rect for the top face (+Y)
    /// @param bottomUVRect UV sub-rect for the bottom face (-Y)
    /// @param yawRadians Rotation around +Y, applied about `center`
    /// @param tileRepeatX UV tile repeat count across each face's width
    /// @param tileRepeatY UV tile repeat count across each face's height
    RLitCube(const ResolvedPipelineDesc& pipelineDesc, const glm::vec3& center, float size,
             const UVRect& sideUVRect = UVRect::identity(), const UVRect& topUVRect = UVRect::identity(),
             const UVRect& bottomUVRect = UVRect::identity(), float yawRadians = 0.0f, uint32_t tileRepeatX = 1,
             uint32_t tileRepeatY = 1)
        : mPipelineDesc(pipelineDesc), mCenter(center), mSize(size), mSideUVRect(sideUVRect), mTopUVRect(topUVRect),
          mBottomUVRect(bottomUVRect), mYawRadians(yawRadians), mTileRepeatX(tileRepeatX), mTileRepeatY(tileRepeatY) {}

    void onInit(IRenderer& renderer) override;
    void onRender(IPipeline& pipeline) override;
    void onDestroy(IRenderer& renderer) override;

    /// @brief A cube's bounding sphere
    std::optional<BoundingSphere> getBoundingSphere() const override {
        constexpr float ceHalfDiagonalFactor = 0.8660254f; // sqrt(3)/2
        return BoundingSphere{mCenter, mSize * ceHalfDiagonalFactor};
    }

    /// @brief Draw this cube's geometry into a bound depth-only shadow-cast pipeline
    /// @param shadowCastPipeline The bound depth-only shadow-cast pipeline
    void onShadowPass(IPipeline& shadowCastPipeline);
};

} // namespace Aello::GUI
