#pragma once
#include <memory>

#include <SDL3_mixer/SDL_mixer.h>

namespace rgp {
    class Audio;
    enum class AudioType;
    class AudioManager;

    class Track {
    public:
        explicit Track(AudioManager& audioManager, AudioType type, bool isLooping);
        ~Track();

        Track(const Track&) = delete;
        Track& operator=(const Track&) = delete;

        void play() const;
        void pause() const;
        void stop(Sint64 fadeOutFrames = 0) const;
        void resume() const;

        [[nodiscard]] auto isPlaying() const -> bool;
        [[nodiscard]] auto isPaused() const -> bool;

        void setLooping(bool looping) const;
        void setGain(float gain) const;

    private:
        std::shared_ptr<Audio> m_audio;
        MIX_Track* m_trackPtr;
        SDL_PropertiesID m_trackProps = 0;
    };
}
