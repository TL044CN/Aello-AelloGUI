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

/// @brief Offscreen layer rendering ONE live preview at a time - a lit cube/sphere for a
///        Material, a pannable/zoomable flat plane for a texture/atlas, or a live-emitting
///        particle system for a particle emitter - into its own fixed-size color render
///        target, sampled by AssetPreviewViewportWidget
/// @details One OrbitCameraController drives every mode: Object3D mode lets
///          it orbit/zoom freely, FlatPlane mode locks out rotation so
///          panning/zooming behaves like a 2D pan/zoom instead. Two point
///          lights are repositioned every onUpdate() to sit just off the
///          camera's own position, so a previewed material's lit response
///          stays visible at any orbit angle.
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

    // Object3D mode - both primitives built once per previewMaterial() call, only the
    // currently-selected one (see mPrimitive) is drawn each frame
    MaterialInstance mMaterial;
    std::unique_ptr<RLitCube> mCube;
    std::unique_ptr<RLitSphere> mSphere;

    // FlatPlane mode
    std::shared_ptr<IPipeline> mFlatPipeline;
    std::unique_ptr<ITexture> mFlatTexture;
    std::unique_ptr<VertexBuffer> mFlatQuad;

    // Particles mode
    std::shared_ptr<IPipeline> mParticlePipeline;
    std::unique_ptr<RParticleEmitter> mEmitter;

    /// @brief A previewX() call queued by the previous frame's onRender() (a
    ///        clicked row), applied at the next onUpdate() - see previewX()'s
    ///        own doc comment on why this can't run immediately.
    std::function<void(IRenderer&)> mPendingPreview;

    /// @brief Tear down whatever the currently-active mode owns, resetting to None - called
    ///        at the top of every applyPreviewX() call so switching preview target/mode
    ///        never leaks the previous one's pipeline/texture/renderable
    void teardownCurrent(IRenderer& renderer);

    /// @brief Build mFlatQuad's (position, uv) vertex data against mFlatPipeline - the same
    ///        shape as Aello::RTexturedQuad's own, minus texture ownership (previewTexture()'s
    ///        caller binds the texture externally via its BindFn instead)
    /// @param aspectRatio The bound texture's width/height - the quad is sized to fit
    ///                    within a fixed footprint while preserving this ratio, rather
    ///                    than stretching the texture to a fixed square
    void buildFlatQuad(float aspectRatio);

public:
    /// @param previewWidthPx Fixed width of the offscreen render target, in pixels
    /// @param previewHeightPx Fixed height of the offscreen render target, in pixels
    /// @param resourceManager Currently unused, kept for a future mode that
    ///                        needs to resolve its own supporting assets -
    ///                        must outlive this layer
    AssetPreviewLayer(uint32_t previewWidthPx, uint32_t previewHeightPx, ResourceManager& resourceManager);

    void onAttach(IRenderer& renderer) override;
    void onDetach() override;
    void onDestroy(IRenderer& renderer) override;

    /// @brief No-op - nothing is composited into the main pass, AssetPreviewViewportWidget
    ///        samples getRenderTarget() itself
    void onRender(IRenderer& renderer) override;

    void onShadowPass(IRenderer& renderer) override;
    void onUpdate(float deltaTime, IRenderer& renderer) override;

    /// @name Never consumed - see this class's own doc comment
    /// @details ILayer's default onCursorMove()/onMouseButton()/onMouseScroll()/
    ///          onKeyboard() unconditionally consume (return true) any time a
    ///          camera controller is set, regardless of whether this layer's
    ///          own viewport is actually visible/hovered - since this layer is
    ///          active for the whole time ANY preview is open, that default
    ///          would black-hole every other layer's mouse/keyboard input
    ///          app-wide for as long as a preview stays open. Nothing routes
    ///          camera input through these anyway - PreviewWindow (or, before
    ///          it, AssetPreviewViewportWidget) drives getOrbitController()
    ///          directly, so these are safe (and necessary) to always
    ///          decline.
    ///@{
    bool onCursorMove(const CursorEvent& event) override;
    bool onMouseButton(const MouseButtonEvent& event) override;
    bool onMouseScroll(const MouseScrollEvent& event) override;
    bool onKeyboard(const KeyboardEvent& event) override;
    ///@}

    /// @brief Get the render target AssetPreviewViewportWidget samples
    const std::shared_ptr<IRenderTarget>& getRenderTarget() const;

    /// @brief Get the orbit camera controller driving this layer's one preview camera - for
    ///        AssetPreviewViewportWidget to forward drag/scroll input into directly
    OrbitCameraController& getOrbitController() const;

    /// @brief Get what this layer is currently showing
    AssetPreviewMode getMode() const;

    /// @brief Set which primitive Object3D mode draws a previewed material on - takes effect
    ///        immediately, no re-preview needed (both are already built)
    void setPrimitive(AssetPreviewPrimitive primitive);

    /// @brief Get which primitive Object3D mode currently draws on
    AssetPreviewPrimitive getPrimitive() const;

    /// @brief Queue switching to Object3D mode: instantiate `material` fresh against this
    ///        layer's own render target, and build both the cube and sphere against its
    ///        pipeline (see setPrimitive() to toggle which one draws)
    /// @details Deferred to the next onUpdate() rather than applied immediately: a row
    ///          click arrives from an ImGui-drawing layer's onRender(), which runs AFTER
    ///          this frame's onShadowPass() has already recorded draw calls referencing
    ///          the CURRENTLY previewed cube/sphere/pipeline into the still-unsubmitted
    ///          command buffer - destroying them right here would corrupt that recording
    ///          before it's even been submitted, which no amount of waitIdle() can fix
    ///          (there's nothing "in flight" yet to wait for). Applying it instead at the
    ///          very start of the NEXT frame's onUpdate() - before that frame's own
    ///          onShadowPass() records anything - makes the teardown/rebuild safe.
    /// @param renderer The renderer to instantiate against
    /// @param material The material to preview
    void previewMaterial(IRenderer& renderer, const std::shared_ptr<IMaterialAsset>& material);

    /// @brief Queue switching to FlatPlane mode: show one texture/atlas as a
    ///        pannable/zoomable world-space plane
    /// @details Deferred - see previewMaterial()'s own doc comment for why.
    /// @param renderer The renderer to instantiate against
    /// @param bindFn Resolves and binds the texture to preview into this layer's own fresh
    ///               pipeline's "diffuseTexture" slot - same BindFn contract as
    ///               TexturePreviewWidget/PreviewListView::Entry, so a caller already
    ///               building one of those for a list row can reuse it verbatim here
    void previewTexture(IRenderer& renderer, TexturePreviewWidget::BindFn bindFn);

    /// @brief Queue switching to Particles mode: show one live-emitting particle emitter
    /// @details Deferred - see previewMaterial()'s own doc comment for why.
    /// @param renderer The renderer to instantiate against
    /// @param emitterAsset The emitter to preview
    void previewParticleEmitter(IRenderer& renderer, const std::shared_ptr<IParticleEmitterAsset>& emitterAsset);

private:
    /// @brief The actual previewMaterial() logic, run once it's safe to (see its doc comment)
    void applyPreviewMaterial(IRenderer& renderer, const std::shared_ptr<IMaterialAsset>& material);

    /// @brief The actual previewTexture() logic, run once it's safe to (see its doc comment)
    void applyPreviewTexture(IRenderer& renderer, const TexturePreviewWidget::BindFn& bindFn);

    /// @brief The actual previewParticleEmitter() logic, run once it's safe to (see its doc comment)
    void applyPreviewParticleEmitter(IRenderer& renderer, const std::shared_ptr<IParticleEmitterAsset>& emitterAsset);
};

} // namespace Aello::GUI
