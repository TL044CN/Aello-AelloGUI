/**
 * @file LitSphereRenderable.hpp
 * @author Shodan
 * @brief A latitude/longitude UV-sphere, textured and lit via a Material - RLitCube's round
 *        counterpart, local to AssetPreviewLayer's Object3D preview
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

/// @brief A latitude/longitude UV-sphere, textured and lit via a Material - the same
///        position+normal+uv+tangent vertex shape as RLitCube
/// @ingroup cpp_api
class RLitSphere : public IRenderable {
private:
    std::unique_ptr<VertexBuffer> mVertexBuffer;
    std::unique_ptr<VertexBuffer> mShadowVertexBuffer;
    IPipeline* mShadowCastPipeline = nullptr;
    ResolvedPipelineDesc mPipelineDesc;
    glm::vec3 mCenter;
    float mRadius;
    UVRect mUVRect;
    uint32_t mRings;
    uint32_t mSegments;
    bool mCounterClockwise;
    glm::mat4 mWorldMatrix;

public:
    /// @brief Construct a lit sphere
    /// @param pipelineDesc Pipeline descriptor to draw with
    /// @param center World-space center
    /// @param radius World-space radius
    /// @param uvRect UV sub-rect mapped across the sphere
    /// @param rings Latitude subdivisions
    /// @param segments Longitude subdivisions
    /// @param counterClockwise Whether to use counter-clockwise winding (default:
    ///                         clockwise)
    RLitSphere(const ResolvedPipelineDesc& pipelineDesc, const glm::vec3& center, float radius,
               const UVRect& uvRect = UVRect::identity(), uint32_t rings = 16, uint32_t segments = 24,
               bool counterClockwise = false)
        : mPipelineDesc(pipelineDesc), mCenter(center), mRadius(radius), mUVRect(uvRect), mRings(rings),
          mSegments(segments), mCounterClockwise(counterClockwise) {}

    void onInit(IRenderer& renderer) override;
    void collectDrawCommands(std::vector<DrawCommand>& out) const override;
    void onDestroy(IRenderer& renderer) override;

    std::optional<BoundingSphere> getBoundingSphere() const override;

    /// @brief Draw this sphere's geometry into a bound depth-only shadow-cast pipeline
    /// @param shadowCastPipeline The bound depth-only shadow-cast pipeline
    void onShadowPass(IPipeline& shadowCastPipeline);
};

} // namespace Aello::GUI
