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
        struct TextureSource {
            const char* bin;
            const char* path;
        };

        RendererEngine& m_renderer;
        AssetManager& m_assetManager;
        const std::array<TextureSource, static_cast<size_t>(TextureType::Count)> m_textureSources;
        std::array<std::weak_ptr<Texture>, static_cast<size_t>(TextureType::Count)> m_textureCache;
    };
}
