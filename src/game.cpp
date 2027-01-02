#include <SDL3/SDL.h>

#include "game.h"
#include "util/util_logger.h"

rgp::Game::Game() : m_sceneManager(m_ctx) {
    util::logging::log("Game manager and subsystems initialized.");
}

rgp::Game::~Game() {
    util::logging::log("Unloading game...");
}

void rgp::Game::handleEvent(const SDL_Event* event) {
    if (m_ctx.getEventManager().processEvent(*event)) return;

    if (event->type == SDL_EVENT_KEY_DOWN) 
        m_ctx.getInputManager().updateKeyDownState(event->key.scancode, true);
    else if (event->type == SDL_EVENT_KEY_UP) 
        m_ctx.getInputManager().updateKeyDownState(event->key.scancode, false);
}

auto rgp::Game::update() -> bool {
    m_ctx.getTimeManager().updateDeltaTime();

    if (!m_sceneManager.updateCurrentScene()) return false;

    m_ctx.getInputManager().keepTrackOfPreviousState();
    return true;
}

void rgp::Game::draw() {
    m_ctx.getRendererEngine().clearAndPresent([this]() -> void {
        m_sceneManager.drawCurrentScene();
    });
}
