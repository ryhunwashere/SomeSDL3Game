#pragma once
#include <string>
#include <SDL3_mixer/SDL_mixer.h>

#include "../manager/manager_asset.h"

namespace rgp {
    class Audio {
    public:
        explicit Audio(AssetManager& assetManager, MIX_Mixer* mixer, std::string_view binPath, std::string_view audioPath);
        ~Audio();

        [[nodiscard]] auto getAudioPtr() const -> MIX_Audio* { return m_audioPtr; }
        [[nodiscard]] auto getPath() const -> std::string_view { return m_path; }

        Audio(const Audio&) = delete;
        Audio& operator=(const Audio&) = delete;

    private:
        AssetManager::Stream m_stream;
        std::string m_path;
        MIX_Audio* m_audioPtr;
    };
}
