#include "asset_audio.h"

#include <string>

#include "../except_sdl.h"
#include "../manager/manager_asset.h"
#include "../util/util_logger.h"

rgp::Audio::Audio(AssetManager& assetManager, MIX_Mixer* mixer, const std::string_view binPath, const std::string_view audioPath)
    : m_stream(assetManager.getStream(binPath, audioPath)),
      m_path(audioPath) {
    m_audioPtr = MIX_LoadAudio_IO(mixer, m_stream.get(), false, false);
    if (!m_audioPtr)
        throw SDLException("Audio loading failure");

    util::logging::log("Audio loaded: %s", m_path.c_str());
}

rgp::Audio::~Audio() {
    if (m_audioPtr) {
        MIX_DestroyAudio(m_audioPtr);
        util::logging::log("Audio destroyed: %s", m_path.c_str());
    }
}
