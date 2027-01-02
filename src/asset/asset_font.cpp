#include <SDL3_ttf/SDL_ttf.h>
#include "asset_font.h"

#include "../except_sdl.h"
#include "../manager/manager_asset.h"
#include "../util/util_logger.h"

rgp::Font::Font(AssetManager& assetManager, const std::string_view binPath, const std::string_view fontPath, const float size, const TTF_HorizontalAlignment align)
    : m_stream(assetManager.getStream(binPath, fontPath)),
      m_path(fontPath),
      m_fontPtr(TTF_OpenFontIO(m_stream.get(), false, size)) {
    if (!m_fontPtr)
        throw SDLException("Font failed to load");

    TTF_SetFontWrapAlignment(m_fontPtr, align);

    util::logging::log("Font loaded: %s | Size: %f", m_path.c_str(), size);
}

rgp::Font::~Font() {
    if (m_fontPtr) {
        TTF_CloseFont(m_fontPtr);
        m_fontPtr = nullptr;
        util::logging::log("Font destroyed: %s", m_path.c_str());
    }
}