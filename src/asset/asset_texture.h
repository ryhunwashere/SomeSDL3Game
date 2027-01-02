#pragma once
#include <SDL3/SDL.h>
#include <string>
#include <string_view>

#include "../manager/manager_asset.h"

namespace rgp {
    class RendererEngine;

    class Texture {
    public:
        Texture(AssetManager& assetManager, RendererEngine& renderer, std::string_view binPath, std::string_view texturePath);
        ~Texture();

        [[nodiscard]] auto getTexturePtr()      const -> SDL_Texture* { return m_texturePtr; }
        [[nodiscard]] auto getWidth()           const -> float        { return m_textureWidth; }
        [[nodiscard]] auto getHeight()          const -> float        { return m_textureHeight; }

        Texture(const Texture&)                               = delete;
        auto operator=(const Texture&) -> Texture&            = delete;

    private:
        AssetManager::Stream m_stream;
        std::string m_path;
        SDL_Texture* m_texturePtr;
        float m_textureWidth  = 0.0f;
        float m_textureHeight = 0.0f;
    };
}
