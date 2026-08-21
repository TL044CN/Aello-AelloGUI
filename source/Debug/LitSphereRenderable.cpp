/**
 * @file LitSphereRenderable.cpp
 * @author Shodan
 * @brief A latitude/longitude UV-sphere, textured and lit via a Material - RLitCube's round
 *        counterpart, local to AssetPreviewLayer's Object3D preview
 * @version 0.1
 * @date 2026-08-20
 *
 * @copyright Copyright (c) 2026
 *
 */
#include <Aello_GUI/Debug/LitSphereRenderable.hpp>

#include <Aello/Renderer/IPipeline.hpp>
#include <Aello/Renderer/IRenderer.hpp>
#include <Aello/Renderer/Renderables/Detail/LitPrimitiveCommon.hpp>

#include <glm/gtc/matrix_transform.hpp>

#include <cmath>
#include <numbers>
#include <vector>

namespace Aello::GUI {

namespace {

Detail::PositionNormalUV vertexAt(float radius, const UVRect& uvRect, uint32_t rings, uint32_t segments, uint32_t ring,
                                  uint32_t segment) {
    constexpr float kPi = std::numbers::pi_v<float>;
    float phi = kPi * static_cast<float>(ring) / static_cast<float>(rings);
    float theta = 2.0f * kPi * static_cast<float>(segment) / static_cast<float>(segments);

    glm::vec3 normal(std::sin(phi) * std::cos(theta), std::cos(phi), std::sin(phi) * std::sin(theta));
    glm::vec3 tangent = glm::vec3(-std::sin(theta), 0.0f, std::cos(theta));
    glm::vec2 uv = uvRect.apply(glm::vec2(static_cast<float>(segment) / static_cast<float>(segments),
                                          static_cast<float>(ring) / static_cast<float>(rings)));

    return Detail::PositionNormalUV{normal * radius, normal, uv, tangent};
}

std::vector<Detail::PositionNormalUV> buildVertices(float radius, const UVRect& uvRect, uint32_t rings,
                                                    uint32_t segments, bool counterClockwise) {
    std::vector<Detail::PositionNormalUV> vertices;
    vertices.reserve(static_cast<size_t>(rings) * segments * 6);

    auto pushTriangle = [&](const Detail::PositionNormalUV& a, const Detail::PositionNormalUV& b,
                            const Detail::PositionNormalUV& c) {
        glm::vec3 faceNormal = glm::cross(b.position - a.position, c.position - a.position);
        glm::vec3 avgNormal = a.normal + b.normal + c.normal;
        // (a, b, c)'s own winding points outward when this is true - clockwise-as-
        // seen-from-outside (the default, see RLitCube's own doc comment) wants that
        // flipped to (a, c, b) instead; counter-clockwise wants it kept as-is.
        bool outwardIsGiven = glm::dot(faceNormal, avgNormal) > 0.0f;
        if (outwardIsGiven != counterClockwise) {
            vertices.push_back(a);
            vertices.push_back(c);
            vertices.push_back(b);
        } else {
            vertices.push_back(a);
            vertices.push_back(b);
            vertices.push_back(c);
        }
    };

    for (uint32_t ring = 0; ring < rings; ++ring) {
        for (uint32_t segment = 0; segment < segments; ++segment) {
            Detail::PositionNormalUV topLeft = vertexAt(radius, uvRect, rings, segments, ring, segment);
            Detail::PositionNormalUV topRight = vertexAt(radius, uvRect, rings, segments, ring, segment + 1);
            Detail::PositionNormalUV bottomLeft = vertexAt(radius, uvRect, rings, segments, ring + 1, segment);
            Detail::PositionNormalUV bottomRight = vertexAt(radius, uvRect, rings, segments, ring + 1, segment + 1);

            pushTriangle(bottomLeft, topLeft, topRight);
            pushTriangle(bottomLeft, topRight, bottomRight);
        }
    }

    return vertices;
}

} // namespace

void RLitSphere::onInit(IRenderer& renderer) {
    auto pipeline = Detail::getPipelineOrThrow(renderer, mPipelineDesc);

    mWorldMatrix = glm::translate(glm::mat4(1.0f), mCenter);

    auto vertices = buildVertices(mRadius, mUVRect, mRings, mSegments, mCounterClockwise);
    mVertexBuffer =
        Detail::createVertexBufferOrThrow(*pipeline, static_cast<uint32_t>(vertices.size()), BufferUsage::Static);
    for (const auto& vertex : vertices) {
        auto element = mVertexBuffer->createElement();
        element.setName("input.position", vertex.position);
        element.setName("input.normal", vertex.normal);
        element.setName("input.uv", vertex.uv);
        element.setName("input.tangent", vertex.tangent);
    }

    pipeline->uploadVertexBuffer(mVertexBuffer);
}

void RLitSphere::onRender(IPipeline& pipeline) {
    pipeline.pushObjectConstants(mWorldMatrix);
    pipeline.draw(mVertexBuffer);
}

void RLitSphere::onDestroy(IRenderer& renderer) {
    Detail::destroyVertexBuffer(renderer, mPipelineDesc, mVertexBuffer);
    Detail::destroyShadowBuffer(mShadowVertexBuffer, mShadowCastPipeline);
}

void RLitSphere::onShadowPass(IPipeline& shadowCastPipeline) {
    Detail::drawShadowPass(shadowCastPipeline, mShadowVertexBuffer, mShadowCastPipeline, mWorldMatrix, [&] {
        return buildVertices(mRadius, mUVRect, mRings, mSegments, mCounterClockwise);
    });
}

std::optional<BoundingSphere> RLitSphere::getBoundingSphere() const {
    return BoundingSphere{mCenter, mRadius};
}

} // namespace Aello::GUI
