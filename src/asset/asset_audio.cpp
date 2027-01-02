#include "asset_audio.h"

#include <string>
#include <SDL3/SDL_log.h>

#include "../except_sdl.h"
#include "../manager/manager_asset.h"

rgp::Audio::Audio(AssetManager& assetManager, MIX_Mixer* mixer, const std::string_view binPath, const std::string_view audioPath) {
    const auto audioStream = assetManager.getStream(binPath, audioPath);
    m_audioPtr = MIX_LoadAudio_IO(mixer, audioStream.get(), false, false);
    if (!m_audioPtr)
        throw SDLException("Audio loading failure");

    SDL_Log("Audio loaded: %.*s", static_cast<int>(audioPath.size()), audioPath.data());
}

rgp::Audio::~Audio() {
    if (m_audioPtr) {
        MIX_DestroyAudio(m_audioPtr);
        SDL_Log("Audio destroyed");
    }
}
