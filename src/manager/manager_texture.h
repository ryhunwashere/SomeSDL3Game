#pragma once
#include <array>
#include <memory>

#include "../asset/asset_texture.h"
#include "../enum/enum_texture_type.h"

namespace rgp {
    class AssetManager;
    class RendererEngine;

    class TextureManager {
    public:
        explicit TextureManager(RendererEngine& renderer, AssetManager& assetManager);
        ~TextureManager() = default;

        auto getTexture(TextureType type) -> std::shared_ptr<Texture>;

    private:
        RendererEngine& m_renderer;
        AssetManager& m_assetManager;
        const std::array<const char*, static_cast<size_t>(TextureType::Count)> m_texturePaths;
        std::array<std::weak_ptr<Texture>, static_cast<size_t>(TextureType::Count)> m_textureCache;
    };
}
