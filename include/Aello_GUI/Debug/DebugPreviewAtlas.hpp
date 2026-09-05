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

/// @brief The GPU resources every AtlasThumbnailWidget draws with - bundled together since
///        both must be kept alive for exactly as long as any thumbnail may still be drawn
///        (see IPipeline::bindTexture()'s own doc comment on texture lifetime)
/// @ingroup cpp_api
struct DebugPreviewAtlasHandle {
    std::shared_ptr<IPipeline> pipeline; ///< "dragTexture" binding samples the packed atlas
    std::shared_ptr<ITexture> texture;   ///< Never sampled by name directly - kept alive purely
                                         ///< for its GPU handles, which pipeline's descriptor
                                         ///< set references
};

/// @brief Packs every texture a debug-menu preview list wants to show into ONE shared
///        texture, so every row can draw through ONE shared pipeline (a UVRect sub-rect
///        selects which packed region a given row shows) instead of one dedicated
///        pipeline+texture per row
/// @details Two-phase API: addSource() every image first (each downscaled to
///          its own display size, so many thumbnails fit within the packer's
///          fixed 2048x2048 budget - see TextureAtlasPacking.hpp), then
///          build() once. getRegion() is only meaningful after build().
/// @ingroup cpp_api
class DebugPreviewAtlas {
private:
    std::vector<PackSource> mSources;
    std::unordered_set<std::string> mRegisteredKeys;
    std::unordered_map<std::string, UVRect> mRegions;

public:
    /// @brief Register a texture to include in the packed atlas, downscaled to exactly
    ///        `size` first (nearest-neighbor - these are small debug thumbnails, not
    ///        production assets) - must be called before build()
    /// @details Re-registering an already-used key is a no-op (keeps whichever copy was
    ///          registered first) - the same underlying image referenced by two different
    ///          rows (e.g. a material's texture also shown standalone under Textures) is
    ///          only packed, and only downscaled, once.
    /// @param key Unique lookup key for this image - passed back to getRegion()
    /// @param source The already-loaded texture to downscale and pack
    /// @param size The exact pixel size to downscale to before packing - should match
    ///             whatever size the row will actually be displayed at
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
