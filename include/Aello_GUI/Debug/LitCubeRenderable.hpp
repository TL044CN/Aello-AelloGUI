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
/// @ingroup cpp_api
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
    bool mCounterClockwise;
    glm::mat4 mWorldMatrix;

public:
    struct ConstructionParams {
        glm::vec3 center;                         ///< World-space center of the cube
        float size;                               ///< World-space edge length
        UVRect sideUVRect = UVRect::identity();   ///< UV sub-rect for the four side faces (+-X, +-Z)
        UVRect topUVRect = UVRect::identity();    ///< UV sub-rect for the top face (+Y)
        UVRect bottomUVRect = UVRect::identity(); ///< UV sub-rect for the bottom face (-Y)
        float yawRadians = 0.0f;                  ///< Rotation around +Y, applied about `center`
        uint32_t tileRepeatX = 1;                 ///< UV tile repeat count across each face's width
        uint32_t tileRepeatY = 1;                 ///< UV tile repeat count across each face's height
        bool counterClockwise =
            false; ///< Whether to use counter-clockwise winding for the cube's faces (default: false, clockwise)
    };

    /// @brief Construct a lit cube
    /// @param params Construction parameters for the cube
    RLitCube(const ConstructionParams& params, const ResolvedPipelineDesc& pipelineDesc)
        : mPipelineDesc(pipelineDesc), mCenter(params.center), mSize(params.size), mSideUVRect(params.sideUVRect),
          mTopUVRect(params.topUVRect), mBottomUVRect(params.bottomUVRect), mYawRadians(params.yawRadians),
          mTileRepeatX(params.tileRepeatX), mTileRepeatY(params.tileRepeatY),
          mCounterClockwise(params.counterClockwise) {}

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
