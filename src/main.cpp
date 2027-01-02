#define SDL_MAIN_USE_CALLBACKS 1

#include "except_sdl.h"
#include <SDL3/SDL.h>
#include <SDL3/SDL_main.h>
#include "game.h"
#include "util/util_logger.h"

auto SDL_AppInit(void** appstate, [[maybe_unused]] int argc, [[maybe_unused]] char* argv[]) -> SDL_AppResult {
#ifndef NDEBUG
    SDL_SetLogPriority(SDL_LOG_CATEGORY_APPLICATION, SDL_LOG_PRIORITY_DEBUG);
#endif

    try {
        auto game = std::make_unique<rgp::Game>();
        *appstate = game.release();
        return SDL_APP_CONTINUE;
    } catch (const rgp::SDLException& err) {
        rgp::util::logging::logError("[ERROR] Init error: %s", err.what());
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
        SDL_SetError("[ERROR] Handle event error: \n\t%s", err.what());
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
        SDL_SetError("[ERROR] Iterate error: \n\t%s", err.what());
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

    if (result != SDL_APP_SUCCESS) {
        rgp::util::logging::logError("%s", SDL_GetError());
    }

    rgp::util::logging::log("App result: %s", result == SDL_APP_SUCCESS ? "SUCCESS" : "FAILED");
}