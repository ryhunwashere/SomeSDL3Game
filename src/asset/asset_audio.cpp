#include "asset_audio.h"

#include <SDL3/SDL_log.h>

#include "../except_sdl.h"

rgp::Audio::Audio(MIX_Mixer* mixer, const IOStreamHandle& audioStream) {
    m_audioPtr = MIX_LoadAudio_IO(mixer, audioStream.get(), false, false);
    if (!m_audioPtr)
        throw SDLException("Audio loading failure");

    SDL_Log("Audio loaded");
}

rgp::Audio::~Audio() {
    if (m_audioPtr) {
        MIX_DestroyAudio(m_audioPtr);
        SDL_Log("Audio destroyed");
    }
}
