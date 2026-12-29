#pragma once
#include <array>
#include <memory>

#include "../asset/asset_pak.h"
#include "../asset/asset_texture.h"
#include "../enum/enum_texture_type.h"

namespace rgp {
    class RendererEngine;

    class TextureManager {
    public:
        explicit TextureManager(RendererEngine& renderer, PakFile& pak);
        ~TextureManager() = default;

        auto getTexture(TextureType type) -> Texture*;
        void unloadTexture(TextureType type);

    private:
        RendererEngine& m_renderer;
        PakFile& m_pak;
        const std::array<const char*, static_cast<size_t>(TextureType::Count)> m_textureNames;
        std::array<std::unique_ptr<Texture>, static_cast<size_t>(TextureType::Count)> m_textureCache;
    };
}
