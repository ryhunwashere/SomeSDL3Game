#include <utility>
#include <SDL3_ttf/SDL_ttf.h>
#include "asset_font.h"

#include "../except_sdl.h"

rgp::Font::Font(IOStreamHandle fontStream, const float size, const TTF_HorizontalAlignment align)
    : m_stream(std::move(fontStream)),
      m_fontPtr(TTF_OpenFontIO(m_stream.get(), false, size)) {
    if (!m_fontPtr)
        throw SDLException("Font failed to load");

    TTF_SetFontWrapAlignment(m_fontPtr, align);

    SDL_Log("Font loaded. Size: %f", size);
}

rgp::Font::~Font() {
    if (m_fontPtr) {
        TTF_CloseFont(m_fontPtr);
        m_fontPtr = nullptr;
        SDL_Log("Font destroyed");
    }
}