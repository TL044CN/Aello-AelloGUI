/**
 * @file LitCubeRenderable.cpp
 * @author Shodan
 * @brief An axis-aligned cube with per-face normals, textured and lit via a Material -
 *        local to AssetPreviewLayer's Object3D preview
 * @version 0.1
 * @date 2026-08-20
 *
 * @copyright Copyright (c) 2026
 *
 */
#include <Aello_GUI/Debug/LitCubeRenderable.hpp>

#include <Aello/Renderer/IPipeline.hpp>
#include <Aello/Renderer/IRenderer.hpp>
#include <Aello/Renderer/Renderables/Detail/LitPrimitiveCommon.hpp>

#include <glm/gtc/matrix_transform.hpp>

#include <cmath>
#include <utility>
#include <vector>

namespace Aello::GUI {

namespace {

std::vector<Detail::PositionNormalUV> buildVertices(float size, const UVRect& sideUVRect, const UVRect& topUVRect,
                                                    const UVRect& bottomUVRect, uint32_t tileRepeatX,
                                                    uint32_t tileRepeatY, bool counterClockwise) {
    float half = size * 0.5f;
    glm::vec3 normals[6] = {
        {1.0f, 0.0f, 0.0f},  {-1.0f, 0.0f, 0.0f}, {0.0f, 1.0f, 0.0f},
        {0.0f, -1.0f, 0.0f}, {0.0f, 0.0f, 1.0f},  {0.0f, 0.0f, -1.0f},
    };

    std::vector<Detail::PositionNormalUV> vertices;
    vertices.reserve(static_cast<size_t>(36) * tileRepeatX * tileRepeatY);

    float cellSizeX = size / static_cast<float>(tileRepeatX);
    float cellSizeY = size / static_cast<float>(tileRepeatY);

    for (const auto& baseNormal : normals) {
        glm::vec3 worldUp =
            (std::abs(baseNormal.y) > 0.99f) ? glm::vec3(0.0f, 0.0f, 1.0f) : glm::vec3(0.0f, 1.0f, 0.0f);
        glm::vec3 normal = baseNormal;
        glm::vec3 right = glm::normalize(glm::cross(worldUp, baseNormal));
        glm::vec3 up = glm::cross(baseNormal, right);

        const UVRect& uvRect = (baseNormal.y > 0.5f) ? topUVRect : (baseNormal.y < -0.5f) ? bottomUVRect : sideUVRect;

        glm::vec3 faceOrigin = normal * half - right * half - up * half;

        for (uint32_t row = 0; row < tileRepeatY; ++row) {
            for (uint32_t col = 0; col < tileRepeatX; ++col) {
                glm::vec3 cellOrigin = faceOrigin + right * (cellSizeX * static_cast<float>(col)) +
                                       up * (cellSizeY * static_cast<float>(row));

                glm::vec3 bottomLeft = cellOrigin;
                glm::vec3 bottomRight = cellOrigin + right * cellSizeX;
                glm::vec3 topRight = cellOrigin + right * cellSizeX + up * cellSizeY;
                glm::vec3 topLeft = cellOrigin + up * cellSizeY;

                glm::vec3 positions1[3] = {bottomLeft, topLeft, topRight};
                glm::vec2 uvs1[3] = {uvRect.apply({0.0f, 1.0f}), uvRect.apply({0.0f, 0.0f}),
                                     uvRect.apply({1.0f, 0.0f})};
                glm::vec3 positions2[3] = {bottomLeft, topRight, bottomRight};
                glm::vec2 uvs2[3] = {uvRect.apply({0.0f, 1.0f}), uvRect.apply({1.0f, 0.0f}),
                                     uvRect.apply({1.0f, 1.0f})};

                // The above is wound clockwise-as-seen-from-outside - swap each
                // triangle's last two vertices to reverse it for a
                // counter-clockwise-expecting pipeline instead (see this class's own
                // counterClockwise doc comment).
                if (counterClockwise) {
                    std::swap(positions1[1], positions1[2]);
                    std::swap(uvs1[1], uvs1[2]);
                    std::swap(positions2[1], positions2[2]);
                    std::swap(uvs2[1], uvs2[2]);
                }

                for (int i = 0; i < 3; ++i) {
                    vertices.push_back({positions1[i], normal, uvs1[i], right});
                }
                for (int i = 0; i < 3; ++i) {
                    vertices.push_back({positions2[i], normal, uvs2[i], right});
                }
            }
        }
    }

    return vertices;
}

} // namespace

void RLitCube::onInit(IRenderer& renderer) {
    auto pipeline = Detail::getPipelineOrThrow(renderer, mPipelineDesc);

    mWorldMatrix = glm::rotate(glm::translate(glm::mat4(1.0f), mCenter), mYawRadians, glm::vec3(0.0f, 1.0f, 0.0f));

    auto vertices =
        buildVertices(mSize, mSideUVRect, mTopUVRect, mBottomUVRect, mTileRepeatX, mTileRepeatY, mCounterClockwise);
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

void RLitCube::onRender(IPipeline& pipeline) {
    pipeline.pushObjectConstants(mWorldMatrix);
    pipeline.draw(mVertexBuffer);
}

void RLitCube::onDestroy(IRenderer& renderer) {
    Detail::destroyVertexBuffer(renderer, mPipelineDesc, mVertexBuffer);
    Detail::destroyShadowBuffer(mShadowVertexBuffer, mShadowCastPipeline);
}

void RLitCube::onShadowPass(IPipeline& shadowCastPipeline) {
    Detail::drawShadowPass(shadowCastPipeline, mShadowVertexBuffer, mShadowCastPipeline, mWorldMatrix, [&] {
        return buildVertices(mSize, mSideUVRect, mTopUVRect, mBottomUVRect, mTileRepeatX, mTileRepeatY,
                             mCounterClockwise);
    });
}

} // namespace Aello::GUI
