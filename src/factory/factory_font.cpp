#include <cassert>

#include "factory_font.h"

#include <SDL3_ttf/SDL_ttf.h>

#include "../constant/constant.h"

rgp::FontFactory::FontFactory(AssetManager& assetManager) : m_fontArray([&assetManager] {
    constexpr auto FONT_BIN = constant::bin::GLOBAL;
    constexpr auto ZEN_MARU_GOTHIC_MEDIUM = constant::path::ZEN_MARU_GOTHIC_MEDIUM_TTF_PATH;

    constexpr float OVERSAMPLE_SCALE = 2.0f;
    constexpr float BASE_SIZE = 32.0f;
    constexpr float LOAD_SIZE = BASE_SIZE * OVERSAMPLE_SCALE;

    std::array<std::unique_ptr<Font>, static_cast<size_t>(FontType::Count)> arr{};

    arr[static_cast<size_t>(FontType::ZenMaruMedium32Left)] =
        std::make_unique<Font>(assetManager, FONT_BIN, ZEN_MARU_GOTHIC_MEDIUM, LOAD_SIZE, TTF_HORIZONTAL_ALIGN_LEFT);
    arr[static_cast<size_t>(FontType::ZenMaruMedium32Center)] =
        std::make_unique<Font>(assetManager, FONT_BIN, ZEN_MARU_GOTHIC_MEDIUM, LOAD_SIZE, TTF_HORIZONTAL_ALIGN_CENTER);
    arr[static_cast<size_t>(FontType::ZenMaruMedium32Right)] =
        std::make_unique<Font>(assetManager, FONT_BIN, ZEN_MARU_GOTHIC_MEDIUM, LOAD_SIZE, TTF_HORIZONTAL_ALIGN_RIGHT);

    return arr;
}()) {}

auto rgp::FontFactory::getFont(FontType fontType) const -> Font* {
    assert(fontType != FontType::Count && "'Count' is a forbidden FontType enum");

    const auto index = static_cast<size_t>(fontType);
    assert(index < static_cast<size_t>(FontType::Count) && "Out of bounds font access");

    return m_fontArray[index].get();
}
