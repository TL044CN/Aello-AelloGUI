/**
 * @file DebugPreviewAtlas.hpp
 * @author Shodan
 * @brief Packs every debug-menu preview thumbnail into one shared texture/pipeline
 * @version 0.1
 * @date 2026-08-18
 *
 * @copyright Copyright (c) 2026
 *
 */
#pragma once

#include <Aello/Renderer/ITexture.hpp>
#include <Aello/Renderer/Renderer_fwd.hpp>
#include <Aello/Renderer/UVRect.hpp>
#include <Aello/Resource/ITextureAsset.hpp>
#include <Aello/Resource/TextureAtlasPacking.hpp>

#include <glm/glm.hpp>

#include <memory>
#include <string>
#include <unordered_map>
#include <unordered_set>
#include <vector>

namespace Aello::GUI {

/// @brief The GPU pipeline and texture for drawing preview atlases
/// @ingroup cpp_api
struct DebugPreviewAtlasHandle {
    std::shared_ptr<IPipeline> pipeline; ///< Samples the packed atlas
    std::shared_ptr<ITexture> texture;   ///< The packed texture
};

/// @brief Packs multiple textures into one shared atlas
/// @details Use addSource() to register textures, then build() once, then
///          getRegion() to look up regions.
/// @ingroup cpp_api
class DebugPreviewAtlas {
private:
    std::vector<PackSource> mSources;
    std::unordered_set<std::string> mRegisteredKeys;
    std::unordered_map<std::string, UVRect> mRegions;

public:
    /// @brief Register a texture to include in the packed atlas, downscaled to size
    /// @details Call before build(). Re-registering an already-used key is a
    ///          no-op.
    /// @param key Unique lookup key for this image
    /// @param source The texture to downscale and pack
    /// @param size The pixel size to downscale to before packing
    void addSource(const std::string& key, const std::shared_ptr<ITextureAsset>& source, const glm::uvec2& size);

    /// @brief Pack every registered source into one shared texture, and build the shared
    ///        pipeline every row's AtlasThumbnailWidget draws with
    /// @param renderer The renderer to build the pipeline/texture against
    /// @return The pipeline/texture handle every AtlasThumbnailWidget should share
    DebugPreviewAtlasHandle build(IRenderer& renderer);

    /// @brief Get a previously-registered source's region within the packed atlas
    /// @param key The key passed to addSource()
    /// @return The region, or UVRect::identity() if `key` was never registered (a safe
    ///         default, never throws)
    UVRect getRegion(const std::string& key) const;
};

} // namespace Aello::GUI
