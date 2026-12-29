#pragma once
#include <SDL3_ttf/SDL_ttf.h>

#include "asset_stream.h"

namespace rgp {
    class Font {
    public:
        Font(IOStreamHandle fontStream, float size, TTF_HorizontalAlignment align);
        ~Font();

        Font(const Font&) = delete;
        Font& operator=(const Font&) = delete;

        [[nodiscard]] auto getFontPtr() const -> TTF_Font* { return m_fontPtr; }

    private:
        // TTF requires the stream to stay open until the font is closed.
        IOStreamHandle m_stream;
        TTF_Font* m_fontPtr;
    };
}
