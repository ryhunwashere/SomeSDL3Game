#include <string>
#include "asset_texture.h"

#include "../except_sdl.h"
#include "../engine/engine_renderer.h"
#include "../manager/manager_asset.h"
#include "../util/util_logger.h"

rgp::Texture::Texture(AssetManager& assetManager, RendererEngine& renderer, const std::string_view binPath, const std::string_view texturePath) :
    m_stream(assetManager.getStream(binPath, texturePath)),
    m_path(texturePath),
    m_texturePtr([this, &renderer, &texturePath]() -> SDL_Texture* {
        SDL_Surface* surface = SDL_LoadPNG_IO(m_stream.get(), false);
        if (!surface)
            throw SDLException("Texture surface creation error");

        SDL_Texture* texture = SDL_CreateTextureFromSurface(renderer.getRenderer(), surface);
        SDL_DestroySurface(surface);
        if (!texture)
            throw SDLException("Texture creation error");

        if (!SDL_SetTextureScaleMode(texture, SDL_SCALEMODE_LINEAR))
            throw SDLException("Failed to set texture scale mode");

        if (!SDL_SetTextureColorModFloat(texture, 1.0f, 1.0f, 1.0f)
            || !SDL_SetTextureAlphaModFloat(texture, 1.0f))
            throw SDLException("Failed to set texture default color/alpha mod");

        util::logging::log("Texture loaded: %.*s", static_cast<int>(texturePath.size()), texturePath.data());

        return texture;
    }())
{
    if (!SDL_GetTextureSize(m_texturePtr, &m_textureWidth, &m_textureHeight)) [[unlikely]]
        throw SDLException("Failed to get texture sizes");
}

rgp::Texture::~Texture() {
    if (m_texturePtr) {
        SDL_DestroyTexture(m_texturePtr);
        util::logging::log("Texture destroyed: %s", m_path.c_str());
    }
}
