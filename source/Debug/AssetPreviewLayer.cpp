/**
 * @file AssetPreviewLayer.cpp
 * @author Shodan
 * @brief Implementation of AssetPreviewLayer
 * @version 0.1
 * @date 2026-08-18
 *
 * @copyright Copyright (c) 2026
 *
 */
#include "Aello_GUI/Debug/AssetPreviewLayer.hpp"

#include <Aello/Renderer/IPipeline.hpp>
#include <Aello/Renderer/IShader.hpp>
#include <Aello/Renderer/PipelineDesc.hpp>

namespace Aello::GUI {

namespace {

struct QuadVertex {
    glm::vec3 position;
    glm::vec2 uv;
};

} // namespace

AssetPreviewLayer::AssetPreviewLayer(uint32_t previewWidthPx, uint32_t previewHeightPx,
                                     ResourceManager& resourceManager)
    : mPreviewWidthPx(previewWidthPx), mPreviewHeightPx(previewHeightPx), mResourceManager(resourceManager) {}

void AssetPreviewLayer::onDetach() {}

void AssetPreviewLayer::onRender(IRenderer& /*renderer*/) {}

bool AssetPreviewLayer::onCursorMove(const CursorEvent& /*event*/) {
    return false;
}

bool AssetPreviewLayer::onMouseButton(const MouseButtonEvent& /*event*/) {
    return false;
}

bool AssetPreviewLayer::onMouseScroll(const MouseScrollEvent& /*event*/) {
    return false;
}

bool AssetPreviewLayer::onKeyboard(const KeyboardEvent& /*event*/) {
    return false;
}

const std::shared_ptr<IRenderTarget>& AssetPreviewLayer::getRenderTarget() const {
    return mColorRenderTarget;
}

OrbitCameraController& AssetPreviewLayer::getOrbitController() const {
    return *mOrbitController;
}

AssetPreviewMode AssetPreviewLayer::getMode() const {
    return mMode;
}

void AssetPreviewLayer::setPrimitive(AssetPreviewPrimitive primitive) {
    mPrimitive = primitive;
}

AssetPreviewPrimitive AssetPreviewLayer::getPrimitive() const {
    return mPrimitive;
}

void AssetPreviewLayer::onAttach(IRenderer& renderer) {
    mColorRenderTarget =
        renderer.createColorRenderTarget(mPreviewWidthPx, mPreviewHeightPx, glm::vec4(0.08f, 0.08f, 0.1f, 1.0f));

    float aspect = static_cast<float>(mPreviewWidthPx) / static_cast<float>(mPreviewHeightPx);
    mPreviewCamera = std::make_shared<VulkanPerspectiveCamera>(50.0f, aspect, 0.05f, 100.0f);

    auto controller =
        std::make_unique<OrbitCameraController>(mPreviewCamera, glm::vec3(0.0f), 4.0f, 0.0f, glm::radians(15.0f));
    mOrbitController = controller.get();
    setCameraController(std::move(controller));

    // Fixed world-space positions around the previewed object, not the camera - a
    // rig that tracks the camera stays near head-on to whatever's visible regardless
    // of orbit angle, which reads as flat/shadowless. Key light upper-front-right,
    // dimmer fill opposite/lower, so orbiting reveals real highlight/shadow movement.
    auto lights = std::make_shared<LightSet>();
    lights->lights.push_back(std::make_shared<PointLight>(glm::vec3(3.0f, 4.0f, 3.0f), glm::vec3(1.0f), 1.5f, 20.0f));
    lights->lights.push_back(
        std::make_shared<PointLight>(glm::vec3(-3.0f, 1.5f, -2.5f), glm::vec3(0.6f, 0.65f, 0.75f), 0.75f, 20.0f));
    setLights(std::move(lights));

    setActive(false);
}

void AssetPreviewLayer::onDestroy(IRenderer& renderer) {
    teardownCurrent(renderer);
}

void AssetPreviewLayer::teardownCurrent(IRenderer& renderer) {
    renderer.waitIdle();

    if (mCube) {
        mCube->onDestroy(renderer);
        mCube.reset();
    }
    if (mSphere) {
        mSphere->onDestroy(renderer);
        mSphere.reset();
    }
    mMaterial = MaterialInstance{};

    if (mFlatQuad && mFlatPipeline) mFlatPipeline->destroyVertexBuffer(mFlatQuad);
    mFlatQuad.reset();
    mFlatTexture.reset();
    mFlatPipeline.reset();

    if (mEmitter) {
        mEmitter->onDestroy(renderer);
        mEmitter.reset();
    }
    mParticlePipeline.reset();

    mMode = AssetPreviewMode::None;
}

void AssetPreviewLayer::buildFlatQuad(float aspectRatio) {
    // Fits within a ceSize x ceSize footprint while preserving the texture's own
    // aspect ratio, rather than stretching it to fill a fixed square.
    constexpr float ceSize = 2.0f;
    glm::vec2 extent =
        aspectRatio >= 1.0f ? glm::vec2(ceSize, ceSize / aspectRatio) : glm::vec2(ceSize * aspectRatio, ceSize);
    float halfX = extent.x * 0.5f;
    float halfY = extent.y * 0.5f;
    glm::vec3 topLeft(-halfX, halfY, 0.0f);
    glm::vec3 topRight(halfX, halfY, 0.0f);
    glm::vec3 bottomRight(halfX, -halfY, 0.0f);
    glm::vec3 bottomLeft(-halfX, -halfY, 0.0f);

    QuadVertex vertices[6] = {
        {topLeft, {0.0f, 0.0f}}, {topRight, {1.0f, 0.0f}},    {bottomRight, {1.0f, 1.0f}},
        {topLeft, {0.0f, 0.0f}}, {bottomRight, {1.0f, 1.0f}}, {bottomLeft, {0.0f, 1.0f}},
    };

    mFlatQuad = mFlatPipeline->createVertexBuffer(6, BufferUsage::Static);
    for (const auto& vertex : vertices) {
        auto element = mFlatQuad->createElement();
        element.setName("input.position", vertex.position);
        element.setName("input.uv", vertex.uv);
    }
    mFlatPipeline->uploadVertexBuffer(mFlatQuad);
}

void AssetPreviewLayer::previewMaterial(IRenderer& /*renderer*/, const std::shared_ptr<IMaterialAsset>& material) {
    mPendingPreview = [this, material](IRenderer& r) {
        applyPreviewMaterial(r, material);
    };
}

void AssetPreviewLayer::applyPreviewMaterial(IRenderer& renderer, const std::shared_ptr<IMaterialAsset>& material) {
    teardownCurrent(renderer);

    mMaterial = material->instantiate(renderer, mColorRenderTarget.get());

    constexpr float kCubeSize = 1.6f;
    constexpr float kSphereRadius = 0.9f;
    auto desc = mMaterial.pipeline->getDescriptor();

    bool counterClockwise = material->getFrontFace() == MeshDirection::CounterClockwise;

    UVRect albedoRegion = mMaterial.getTextureRegion("AlbedoMap");

    RLitCube::ConstructionParams cubeParams;
    cubeParams.center = glm::vec3(0.0f);
    cubeParams.size = kCubeSize;
    cubeParams.sideUVRect = albedoRegion;
    cubeParams.topUVRect = albedoRegion;
    cubeParams.bottomUVRect = albedoRegion;
    cubeParams.yawRadians = 0.0f;
    cubeParams.tileRepeatX = 1;
    cubeParams.tileRepeatY = 1;
    cubeParams.counterClockwise = counterClockwise;

    mCube = std::make_unique<RLitCube>(cubeParams, desc);
    mCube->onInit(renderer);

    mSphere =
        std::make_unique<RLitSphere>(desc, glm::vec3(0.0f), kSphereRadius, albedoRegion, 16, 24, counterClockwise);
    mSphere->onInit(renderer);

    mMode = AssetPreviewMode::Object3D;
}

void AssetPreviewLayer::previewTexture(IRenderer& /*renderer*/, TexturePreviewWidget::BindFn bindFn) {
    mPendingPreview = [this, bindFn](IRenderer& r) {
        applyPreviewTexture(r, bindFn);
    };
}

void AssetPreviewLayer::applyPreviewTexture(IRenderer& renderer, const TexturePreviewWidget::BindFn& bindFn) {
    teardownCurrent(renderer);

    auto vertexShader = renderer.loadShader(IShader::Stage::Vertex, AssetId{"shader.aello_gui_world_quad_vert"});
    auto fragmentShader = renderer.loadShader(IShader::Stage::Fragment, AssetId{"shader.aello_gui_world_quad_frag"});
    auto desc = PipelineDesc{}.withShader(vertexShader).withShader(fragmentShader).withCullMode(CullMode::None);
    mFlatPipeline = renderer.createOffscreenPipeline(desc, *mColorRenderTarget);

    // Bind first so the quad can be sized from the texture's own aspect ratio.
    if (bindFn) mFlatTexture = bindFn(*mFlatPipeline);
    float aspectRatio =
        mFlatTexture ? static_cast<float>(mFlatTexture->getWidth()) / static_cast<float>(mFlatTexture->getHeight())
                     : 1.0f;
    buildFlatQuad(aspectRatio);

    mMode = AssetPreviewMode::FlatPlane;
}

void AssetPreviewLayer::previewParticleEmitter(IRenderer& /*renderer*/,
                                               const std::shared_ptr<IParticleEmitterAsset>& emitterAsset) {
    mPendingPreview = [this, emitterAsset](IRenderer& r) {
        applyPreviewParticleEmitter(r, emitterAsset);
    };
}

void AssetPreviewLayer::applyPreviewParticleEmitter(IRenderer& renderer,
                                                    const std::shared_ptr<IParticleEmitterAsset>& emitterAsset) {
    teardownCurrent(renderer);

    auto vertexShader = renderer.loadShader(IShader::Stage::Vertex, AssetId{"shader.particle_vert"});
    auto fragmentShader = renderer.loadShader(IShader::Stage::Fragment, AssetId{"shader.particle_frag"});
    auto desc = PipelineDesc{}
                    .withShader(vertexShader)
                    .withShader(fragmentShader)
                    .withBlendMode(emitterAsset->getData()->blendMode)
                    .withCullMode(CullMode::None)
                    .withDepthWrite(false)
                    .withInstanceAttributeCount(3);
    mParticlePipeline = renderer.createOffscreenPipeline(desc, *mColorRenderTarget);

    mEmitter = std::make_unique<RParticleEmitter>(mParticlePipeline->getDescriptor(), glm::vec3(0.0f), emitterAsset);
    mEmitter->onInit(renderer);

    mMode = AssetPreviewMode::Particles;
}

void AssetPreviewLayer::onShadowPass(IRenderer& renderer) {
    renderer.beginOffscreenPass(*mColorRenderTarget);

    switch (mMode) {
    case AssetPreviewMode::Object3D:
        if (mMaterial.pipeline) {
            pushCameraTo(*mMaterial.pipeline, renderer);
            pushLightsTo(*mMaterial.pipeline);
            mMaterial.pipeline->bind(renderer);
            mMaterial.pushParameters();
            if (mPrimitive == AssetPreviewPrimitive::Cube && mCube) {
                mCube->onRender(*mMaterial.pipeline);
            } else if (mSphere) {
                mSphere->onRender(*mMaterial.pipeline);
            }
            mMaterial.pipeline->unbind(renderer);
        }
        break;
    case AssetPreviewMode::FlatPlane:
        if (mFlatPipeline && mFlatQuad) {
            pushCameraTo(*mFlatPipeline, renderer);
            mFlatPipeline->bind(renderer);
            mFlatPipeline->draw(mFlatQuad);
            mFlatPipeline->unbind(renderer);
        }
        break;
    case AssetPreviewMode::Particles:
        if (mParticlePipeline && mEmitter) {
            pushCameraTo(*mParticlePipeline, renderer);
            mParticlePipeline->bind(renderer);
            mEmitter->onRender(*mParticlePipeline);
            mParticlePipeline->unbind(renderer);
        }
        break;
    case AssetPreviewMode::None:
        break;
    }

    renderer.endOffscreenPass();
}

void AssetPreviewLayer::onUpdate(float deltaTime, IRenderer& renderer) {
    if (mPendingPreview) {
        auto pending = std::move(mPendingPreview);
        mPendingPreview = nullptr;
        pending(renderer);
    }

    updateCameraController(deltaTime);

    if (mMode == AssetPreviewMode::Particles && mEmitter && mParticlePipeline) {
        mEmitter->onUpdate(deltaTime, *mParticlePipeline);
    }
}

} // namespace Aello::GUI
