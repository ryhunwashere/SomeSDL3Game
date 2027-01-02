#pragma once
#include <array>
#include <memory>

#include "../asset/asset_font.h"
#include "../enum/enum_fonttype.h"

namespace rgp {
    class AssetManager;
    class Font;
    enum class FontType;

    class FontFactory {
    public:
        explicit FontFactory(AssetManager& assetManager);
        ~FontFactory() = default;

        [[nodiscard]] auto getFont(FontType fontType) const -> Font*;

    private:
        const std::array<std::unique_ptr<Font>, static_cast<size_t>(FontType::Count)> m_fontArray;
    };
}

