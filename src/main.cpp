#define SDL_MAIN_USE_CALLBACKS 1

#include "except_sdl.h"
#include <SDL3/SDL_main.h>
#include "asset/asset_manifest.h"
#include "game.h"
#include "util/util_logger.h"
#include "util/util_popup.h"

#include <string>
#include <string_view>

namespace {
    void reportFatalError(const std::string_view context, const std::string_view error) {
        const std::string message = "[ERROR] " + std::string(context) + ": " + std::string(error);
        rgp::util::logging::logError("%s", message.c_str());
        rgp::util::popup::showErrorPopup(message);
    }
}

auto SDL_AppInit(void** appstate, [[maybe_unused]] int argc, [[maybe_unused]] char* argv[]) -> SDL_AppResult {
#ifndef NDEBUG
    SDL_SetLogPriority(SDL_LOG_CATEGORY_APPLICATION, SDL_LOG_PRIORITY_DEBUG);
#endif

    try {
        rgp::verifyAssetBins();

        auto game = std::make_unique<rgp::Game>();
        *appstate = game.release();
        return SDL_APP_CONTINUE;
    } catch (const rgp::SDLException& err) {
        reportFatalError("Init error", err.what());
        return SDL_APP_FAILURE;
    }
}

auto SDL_AppEvent(void* appstate, SDL_Event* event) -> SDL_AppResult {
    auto* game = static_cast<rgp::Game*>(appstate);
    try {
        if (event->type == SDL_EVENT_QUIT) return SDL_APP_SUCCESS;

        game->handleEvent(event);
        return SDL_APP_CONTINUE;

    } catch (const rgp::SDLException& err) {
        reportFatalError("Handle event error", err.what());
        return SDL_APP_FAILURE;
    }
}

auto SDL_AppIterate(void* appstate) -> SDL_AppResult {
    auto* game = static_cast<rgp::Game*>(appstate);
    try {
        if (!game->update()) return SDL_APP_SUCCESS;

        game->draw();
        return SDL_APP_CONTINUE;
    } catch (const rgp::SDLException& err) {
        reportFatalError("Iterate error", err.what());
        return SDL_APP_FAILURE;
    }
}

void SDL_AppQuit(void* appstate, const SDL_AppResult result) {
    if (appstate) {
        auto game = std::unique_ptr<rgp::Game>(static_cast<rgp::Game*>(appstate));
        game.reset();
    }

    rgp::util::logging::log("Quitting game...");
    SDL_Quit();

    rgp::util::logging::log("App result: %s", result == SDL_APP_SUCCESS ? "SUCCESS" : "FAILED");
}