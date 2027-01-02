#pragma once
#include <cstdio>
#include <string>
#include <string_view>

#include <SDL3/SDL_messagebox.h>

namespace rgp::util::popup {
    constexpr auto ERROR_TITLE = "SomeSDL3Game Error";

    // Release: show a modal error dialog. Debug: no-op (errors go to terminal).
    inline void showErrorPopup(const std::string_view message) {
#ifndef NDEBUG
        (void)message;
#else
        const std::string text(message);
        if (!SDL_ShowSimpleMessageBox(SDL_MESSAGEBOX_ERROR, ERROR_TITLE, text.c_str(), nullptr))
            std::fprintf(stderr, "%s\n", text.c_str());
#endif
    }
}
