#include <SDL3/SDL.h>
#include <format>

#include "scene_level.h"
#include "../event/event_player_lives_change.h"
#include "../event/event_scene_change.h"
#include "../event/event_scene_reload.h"
#include "../except_sdl.h"
#include "../level/level_script_loader.h"
#include "../util/util_intersect.h"
#include "../util/util_logger.h"

namespace {
    auto loadScriptForScene(const rgp::LevelId id) -> rgp::LevelScript {
        try {
            return rgp::loadLevelScript(id);
        } catch (const rgp::LevelScriptError& error) {
            throw rgp::SDLException(std::string("Level script error: ") + error.what());
        }
    }
}

rgp::LevelScene::LevelScene(GameContext& ctx, const LevelId levelId, const SceneType sceneType) :
    Scene(ctx),
    m_sceneType(sceneType),
    m_script(loadScriptForScene(levelId)),
    m_bulletMng(m_ctx),
    m_enemyMng(m_ctx, m_bulletMng),
    m_timeline(m_script, m_enemyMng, m_bulletMng, m_signals),
    m_player(m_ctx, m_bulletMng, TextureType::PlayerOneSprite, AudioType::PlayerShoot),
    m_currentLivesText(TextEntity(m_ctx, FontType::ZenMaruMedium32Left, "Lives: ")),
    m_viewport{
        .x = RendererEngine::LOGICAL_WIDTH/2 - constant::dimension::VIEWPORT_WIDTH/2,
        .y = (RendererEngine::LOGICAL_HEIGHT - constant::dimension::VIEWPORT_HEIGHT)/2,
        .w = constant::dimension::VIEWPORT_WIDTH,
        .h = constant::dimension::VIEWPORT_HEIGHT,
    }
{
    constexpr float UI_OFFSET_X = 50.0f;
    constexpr float UI_OFFSET_Y = 80.0f;

    m_currentLivesText.setPosition({
        static_cast<float>(m_viewport.x + m_viewport.w) + UI_OFFSET_X,
        UI_OFFSET_Y
    });
    m_currentLivesText.setColor(constant::color::WHITE_OPAQUE);

    auto& eventMng = m_ctx.getEventManager();
    m_livesSubscription = eventMng.subscribe<event::PlayerLivesChangeEvent>([this](const auto& e) -> void {
        if (e.currentLives > 0) {
            m_bulletMng.clearEnemyBullets();
            m_player.setCurrentLives(e.currentLives);
            m_currentLivesText.setText(std::format("Lives: {}", e.currentLives));
        } else {
            m_ctx.getEventManager().publish<event::SceneChangeEvent>({.scene = SceneType::MainMenu});
        }
    });

    if (m_script.meta.background)
        m_backgroundImg = m_ctx.getTextureManager().getTexture(*m_script.meta.background);

    if (m_script.meta.music) {
        m_music.emplace(m_ctx.getAudioManager(), *m_script.meta.music, false);
        m_music->setGain(0.4f);
        m_music->play();
    }

    m_player.setPosition(SPAWN_POSITION);

#ifndef NDEBUG
    m_watchedScriptPath = levelScriptPath(levelId);
    std::error_code ec;
    m_lastWriteTime = std::filesystem::last_write_time(m_watchedScriptPath, ec);
    m_lastFileSize = std::filesystem::file_size(m_watchedScriptPath, ec);
#endif

    util::logging::log("Level '%s' loaded with %zu phase(s).", levelScriptStem(levelId), m_script.phases.size());
}

rgp::LevelScene::~LevelScene() {
    if (m_music) m_music->stop();
    util::logging::log("Level scene unloaded.");
}

void rgp::LevelScene::update(const float) {
    const auto& input = m_ctx.getInputManager();

    if (input.isKeyJustPressed(SDL_SCANCODE_SPACE)) {
        m_isPaused = !m_isPaused;
        if (m_music) {
            if (m_music->isPlaying()) m_music->pause();
            else m_music->resume();
        }
    }

    if (input.isKeyJustPressed(SDL_SCANCODE_ESCAPE))
        m_ctx.getEventManager().publish<event::SceneChangeEvent>({.scene = SceneType::MainMenu});

#ifndef NDEBUG
    pollScriptChanges();
#endif
}

void rgp::LevelScene::fixedUpdate(const float fixedDt) {
    const float deltaTime = m_isPaused ? 0.0f : fixedDt;

    m_timeline.fixedUpdate(deltaTime);

    const bool worldFrozen = m_isPaused || m_timeline.isWorldPaused();
    const float worldDeltaTime = worldFrozen ? 0.0f : fixedDt;

    m_player.fixedUpdate(worldDeltaTime);
    m_bulletMng.fixedUpdate(worldDeltaTime);

    if (worldFrozen) return;

    m_enemyMng.fixedUpdate(worldDeltaTime, m_signals, m_player.getCenter());
    m_enemyMng.resolvePlayerBulletHits(m_bulletMng);

    const auto enemyBullets = m_bulletMng.getEnemyBullets();
    for (size_t i = 0; i < enemyBullets.size(); ++i) {
        if (!util::intersect::hasIntersection(m_player.getCollider(), enemyBullets[i].collider)) continue;

        const uint8_t updatedCurrentLives = m_player.getCurrentLives() - 1;
        m_ctx.getEventManager().publish<event::PlayerLivesChangeEvent>({.currentLives = updatedCurrentLives});
        m_bulletMng.removeEnemyBullet(i);
        break;
    }
}

void rgp::LevelScene::draw(const float alpha) {
    if (m_backgroundImg)
        m_ctx.getRendererEngine().drawScreen(m_backgroundImg->getTexturePtr());
    else
        m_ctx.getRendererEngine().drawScreen(constant::color::BLACK_OPAQUE_F);

    m_currentLivesText.draw(alpha);

    m_ctx.getRendererEngine().drawViewport(&m_viewport, [this, alpha]() -> void {
        m_ctx.getRendererEngine().drawScreen(constant::color::BLACK_OPAQUE_F);
        m_enemyMng.draw(alpha);
        m_player.draw(alpha);
        m_bulletMng.draw(alpha);

        if (m_isPaused)
            m_ctx.getRendererEngine().drawScreen({0.0f, 0.0f, 0.0f, 0.5f});
    });
}

#ifndef NDEBUG
void rgp::LevelScene::pollScriptChanges() {
    if (m_watchedScriptPath.empty()) return;

    std::error_code ec;
    const auto writeTime = std::filesystem::last_write_time(m_watchedScriptPath, ec);
    if (ec) return;
    const auto fileSize = std::filesystem::file_size(m_watchedScriptPath, ec);
    if (ec) return;

    if (writeTime == m_lastWriteTime && fileSize == m_lastFileSize) return;

    m_lastWriteTime = writeTime;
    m_lastFileSize = fileSize;

    try {
        loadLevelScriptFile(m_watchedScriptPath);
    } catch (const std::exception& error) {
        util::logging::logError("Level script reload failed: %s", error.what());
        return;
    }

    m_ctx.getEventManager().publish<event::SceneReloadEvent>({.scene = m_sceneType});
}
#endif
