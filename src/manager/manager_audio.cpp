#include "manager_audio.h"

#include "../except_sdl.h"
#include <string>
#include <SDL3/SDL_init.h>
#include <SDL3/SDL_log.h>

#include <SDL3_mixer/SDL_mixer.h>

#include "../constant/constant.h"

rgp::AudioManager::AudioManager(AssetManager& assetManager) :
    m_assetManager(assetManager),
    m_mixer([]() -> MIX_Mixer* {
        if (!MIX_Init())
            throw SDLException("Failed to init SDL Mixer");

        MIX_Mixer* mixer = MIX_CreateMixerDevice(SDL_AUDIO_DEVICE_DEFAULT_PLAYBACK, nullptr);
        if (!mixer)
            throw SDLException("Failed to create mixer device");

        return mixer;
    }()),
    m_audioPaths([]() -> std::array<const char*, static_cast<size_t>(AudioType::Count)> {
        std::array<const char*, static_cast<size_t>(AudioType::Count)> arr{};

        arr[static_cast<size_t>(AudioType::PlayerShoot)]    = constant::path::PLAYER_SHOOT_WAV_PATH;
        arr[static_cast<size_t>(AudioType::MenuMusic)]      = constant::path::MENU_MUSIC_MP3_PATH;
        arr[static_cast<size_t>(AudioType::LevelOneMusic)]  = constant::path::LEVEL_ONE_MP3_PATH;

        return arr;
    }())
{}

rgp::AudioManager::~AudioManager() {
    SDL_Log("Destroying mixer...");
    MIX_Quit();
}

auto rgp::AudioManager::getAudio(const AudioType type) -> std::shared_ptr<Audio> {
    const auto index = static_cast<size_t>(type);

    if (auto cachedAudio = m_audioCache[index].lock()) {
        SDL_Log("Loading audio from cache: %zu", index);
        return cachedAudio;
    }

    SDL_Log("Loading audio: %zu", index);
    auto audio = std::make_shared<Audio>(m_assetManager, m_mixer, "asset.bin", m_audioPaths[index]);
    m_audioCache[index] = audio;
    return audio;
}
