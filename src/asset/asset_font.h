#pragma once
#include <string_view>
#include <SDL3_ttf/SDL_ttf.h>

#include "../manager/manager_asset.h"

namespace rgp {
    class Font {
    public:
        Font(AssetManager& assetManager, std::string_view binPath, std::string_view fontPath, float size, TTF_HorizontalAlignment align);
        ~Font();

        Font(const Font&) = delete;
        Font& operator=(const Font&) = delete;

        [[nodiscard]] auto getFontPtr() const -> TTF_Font* { return m_fontPtr; }

    private:
        // Font keeps reading from the stream, so it must outlive m_fontPtr
        AssetManager::Stream m_stream;
        TTF_Font* m_fontPtr;
    };
}
