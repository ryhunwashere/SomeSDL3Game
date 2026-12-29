#pragma once
#include <SDL3/SDL.h>
#include <SDL3_mixer/SDL_mixer.h>

#include "asset_stream.h"

namespace rgp {
    class Audio {
    public:
        explicit Audio(MIX_Mixer* mixer, const IOStreamHandle& audioStream);
        ~Audio();

        [[nodiscard]] auto getAudioPtr() const -> MIX_Audio* { return m_audioPtr; }

        Audio(const Audio&) = delete;
        Audio& operator=(const Audio&) = delete;

    private:
        MIX_Audio* m_audioPtr;
    };
}
