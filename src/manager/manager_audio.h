#pragma once
#include <array>
#include <memory>
#include <SDL3_mixer/SDL_mixer.h>

#include "../asset/asset_audio.h"
#include "../asset/asset_pak.h"
#include "../enum/enum_audio_type.h"

namespace rgp {
    class AudioManager {
    public:
        explicit AudioManager(PakFile& pak);
        ~AudioManager();

        auto getAudio(AudioType type) -> Audio*;
        void unloadAudio(AudioType type);

        [[nodiscard]] auto getMixer() const -> MIX_Mixer* { return m_mixer; }

    private:
        MIX_Mixer* m_mixer;
        PakFile& m_pak;
        const std::array<const char*, static_cast<size_t>(AudioType::Count)> m_audioNames;
        std::array<std::unique_ptr<Audio>, static_cast<size_t>(AudioType::Count)> m_audioCache;
    };
}
