#pragma once
#include <array>
#include <memory>
#include <SDL3_mixer/SDL_mixer.h>

#include "../asset/asset_audio.h"
#include "../enum/enum_audio_type.h"

namespace rgp {
    class AssetManager;

    class AudioManager {
    public:
        explicit AudioManager(AssetManager& assetManager);
        ~AudioManager();

        auto getAudio(AudioType type) -> std::shared_ptr<Audio>;

        [[nodiscard]] auto getMixer() const -> MIX_Mixer* { return m_mixer; }

    private:
        struct AudioSource {
            const char* bin;
            const char* path;
        };

        AssetManager& m_assetManager;
        MIX_Mixer* m_mixer;
        const std::array<AudioSource, static_cast<size_t>(AudioType::Count)> m_audioSources;
        std::array<std::weak_ptr<Audio>, static_cast<size_t>(AudioType::Count)> m_audioCache;
    };
}
