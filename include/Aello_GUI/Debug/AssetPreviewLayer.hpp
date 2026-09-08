/**
 * @file AssetPreviewLayer.hpp
 * @author Shodan
 * @brief Offscreen scene rendering a live orbit/pan/zoom preview of one asset at a time
 * @version 0.1
 * @date 2026-08-18
 *
 * @copyright Copyright (c) 2026
 *
 */
#pragma once

#include "Aello_GUI/Debug/LitCubeRenderable.hpp"
#include "Aello_GUI/Debug/LitSphereRenderable.hpp"
#include "Aello_GUI/Debug/TexturePreviewWidget.hpp"

#include <Aello/Camera/OrbitCameraController.hpp>
#include <Aello/Platform/Vulkan/VulkanPerspectiveCamera.hpp>
#include <Aello/Renderer/ILayer.hpp>
#include <Aello/Renderer/IRenderer.hpp>
#include <Aello/Renderer/IRenderTarget.hpp>
#include <Aello/Renderer/Renderables/ParticleEmitterRenderable.hpp>
#include <Aello/Renderer/VertexBuffer.hpp>
#include <Aello/Resource/IMaterialAsset.hpp>
#include <Aello/Resource/IParticleEmitterAsset.hpp>
#include <Aello/Resource/ResourceManager.hpp>

#include <cstdint>
#include <functional>
#include <memory>

namespace Aello::GUI {

/// @brief What AssetPreviewLayer is currently showing
/// @ingroup cpp_api
enum class AssetPreviewMode { None, Object3D, FlatPlane, Particles };

/// @brief Which primitive Object3D mode draws a previewed material on
/// @ingroup cpp_api
enum class AssetPreviewPrimitive { Cube, Sphere };

/// @brief Offscreen layer rendering one live preview at a time into a fixed-size
///        color render target - a lit cube or sphere for a material, a flat plane
///        for a texture, or an emitter for particles
/// @details Object3D mode orbits/zooms. FlatPlane mode pans/zooms.
/// @ingroup cpp_api
class AssetPreviewLayer : public ILayer {
private:
    uint32_t mPreviewWidthPx;
    uint32_t mPreviewHeightPx;
    ResourceManager& mResourceManager;

    std::shared_ptr<IRenderTarget> mColorRenderTarget;
    std::shared_ptr<VulkanPerspectiveCamera> mPreviewCamera;
    OrbitCameraController* mOrbitController = nullptr; ///< Non-owning - owned by ILayer::mCameraController

    AssetPreviewMode mMode = AssetPreviewMode::None;
    AssetPreviewPrimitive mPrimitive = AssetPreviewPrimitive::Cube;

    MaterialInstance mMaterial;
    std::unique_ptr<RLitCube> mCube;
    std::unique_ptr<RLitSphere> mSphere;

    std::shared_ptr<IPipeline> mFlatPipeline;
    std::unique_ptr<ITexture> mFlatTexture;
    std::unique_ptr<VertexBuffer> mFlatQuad;

    std::shared_ptr<IPipeline> mParticlePipeline;
    std::unique_ptr<RParticleEmitter> mEmitter;

    /// @brief Pending preview function called at the next onUpdate()
    std::function<void(IRenderer&)> mPendingPreview;

    /// @brief Tear down the currently-active mode and reset to None
    void teardownCurrent(IRenderer& renderer);

    /// @brief Build the flat quad vertex data, preserving texture aspect ratio
    /// @param aspectRatio The texture's width/height ratio
    void buildFlatQuad(float aspectRatio);

public:
    /// @brief Construct an AssetPreviewLayer
    /// @param previewWidthPx Offscreen render target width in pixels
    /// @param previewHeightPx Offscreen render target height in pixels
    /// @param resourceManager Resource manager instance - must outlive this layer
    AssetPreviewLayer(uint32_t previewWidthPx, uint32_t previewHeightPx, ResourceManager& resourceManager);

    void onAttach(IRenderer& renderer) override;
    void onDetach() override;
    void onDestroy(IRenderer& renderer) override;

    void onRender(IRenderer& renderer) override;

    void onOffscreenPass(IRenderer& renderer) override;
    void onUpdate(float deltaTime, IRenderer& renderer) override;

    /// @name Event handlers - always return false
    /// @details These methods always return false. This lets other layers process
    ///          input while this layer is active.
    ///@{
    bool onCursorMove(const CursorEvent& event) override;
    bool onMouseButton(const MouseButtonEvent& event) override;
    bool onMouseScroll(const MouseScrollEvent& event) override;
    bool onKeyboard(const KeyboardEvent& event) override;
    ///@}

    /// @brief Get the render target AssetPreviewViewportWidget samples
    const std::shared_ptr<IRenderTarget>& getRenderTarget() const;

    /// @brief Get the orbit camera controller
    OrbitCameraController& getOrbitController() const;

    /// @brief Get what this layer is currently showing
    AssetPreviewMode getMode() const;

    /// @brief Set which Object3D primitive to show
    void setPrimitive(AssetPreviewPrimitive primitive);

    /// @brief Get which primitive Object3D mode currently draws on
    AssetPreviewPrimitive getPrimitive() const;

    /// @brief Queue switching to Object3D mode: instantiate the material on both
    ///        cube and sphere primitives
    /// @details This call defers to onUpdate() to avoid corrupting in-flight command
    ///          buffers.
    /// @param renderer The renderer to instantiate against
    /// @param material The material to preview
    void previewMaterial(IRenderer& renderer, const std::shared_ptr<IMaterialAsset>& material);

    /// @brief Queue switching to FlatPlane mode: show a texture as a pannable/zoomable
    ///        world-space plane
    /// @details This call defers to onUpdate().
    /// @param renderer The renderer to instantiate against
    /// @param bindFn Binds the texture into the layer's fresh pipeline's
    ///               diffuseTexture slot
    void previewTexture(IRenderer& renderer, TexturePreviewWidget::BindFn bindFn);

    /// @brief Queue switching to Particles mode: show a live particle emitter
    /// @details This call defers to onUpdate().
    /// @param renderer The renderer to instantiate against
    /// @param emitterAsset The emitter to preview
    void previewParticleEmitter(IRenderer& renderer, const std::shared_ptr<IParticleEmitterAsset>& emitterAsset);

private:
    /// @brief Apply material preview logic
    void applyPreviewMaterial(IRenderer& renderer, const std::shared_ptr<IMaterialAsset>& material);

    /// @brief Apply texture preview logic
    void applyPreviewTexture(IRenderer& renderer, const TexturePreviewWidget::BindFn& bindFn);

    /// @brief Apply particle emitter preview logic
    void applyPreviewParticleEmitter(IRenderer& renderer, const std::shared_ptr<IParticleEmitterAsset>& emitterAsset);
};

} // namespace Aello::GUI
