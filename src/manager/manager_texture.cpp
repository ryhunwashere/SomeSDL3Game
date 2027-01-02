#include "manager_texture.h"

#include <SDL3/SDL.h>
#include <memory>

#include "../asset/asset_texture.h"
#include "../constant/constant.h"
#include "../enum/enum_texture_type.h"
#include "../util/util_logger.h"

rgp::TextureManager::TextureManager(RendererEngine& renderer, AssetManager& assetManager) :
    m_renderer(renderer),
    m_assetManager(assetManager),
    m_textureSources([]() -> std::array<TextureSource, static_cast<size_t>(TextureType::Count)> {
        std::array<TextureSource, static_cast<size_t>(TextureType::Count)> arr{};

        arr[static_cast<size_t>(TextureType::PlayerOneSprite)] = {.bin = constant::bin::GLOBAL_GAMEPLAY, .path = constant::path::PLAYER_ONE_SPRITE_PATH};
        arr[static_cast<size_t>(TextureType::EnemyOneSprite)] = {.bin = constant::bin::GLOBAL_GAMEPLAY, .path = constant::path::ENEMY_ONE_SPRITE_PATH};
        arr[static_cast<size_t>(TextureType::PlayerOneBulletSprite)] = {.bin = constant::bin::GLOBAL_GAMEPLAY, .path = constant::path::PLAYER_ONE_BULLET_SPRITE_PATH};
        arr[static_cast<size_t>(TextureType::CircleBulletSprite)] = {.bin = constant::bin::GLOBAL_GAMEPLAY, .path = constant::path::CIRCLE_BULLET_SPRITE_PATH};
        arr[static_cast<size_t>(TextureType::LevelOneBackground)] = {.bin = constant::bin::LEVEL_ONE, .path = constant::path::LEVEL_ONE_BACKGROUND_IMG_PATH};

        return arr;
    }()) {}

auto rgp::TextureManager::getTexture(const TextureType type) -> std::shared_ptr<Texture> {
    const auto index = static_cast<size_t>(type);

    if (auto cachedTexture = m_textureCache[index].lock()) {
        util::logging::log("Loading texture from cache: %zu", index);
        return cachedTexture;
    }

    util::logging::log("Loading texture: %zu", index);
    const auto& [bin, path] = m_textureSources[index];
    auto texture = std::make_shared<Texture>(m_assetManager, m_renderer, bin, path);
    m_textureCache[index] = texture;
    return texture;
}
