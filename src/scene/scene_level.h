#pragma once

#include <chrono>
#include <filesystem>
#include <memory>
#include <optional>

#include "scene.h"
#include "../entity/entity_player.h"
#include "../entity/entity_text.h"
#include "../level/level_script.h"
#include "../level/level_signal.h"
#include "../level/level_timeline.h"
#include "../manager/manager_bullet.h"
#include "../manager/manager_enemy.h"
#include "../type/type_vector2f.h"

namespace rgp {
    class LevelScene final : public Scene {
    public:
        LevelScene(GameContext& ctx, LevelId levelId, SceneType sceneType);
        ~LevelScene() override;

        void update(float dt) override;
        void fixedUpdate(float fixedDt) override;
        void draw(float alpha) override;

        [[nodiscard]] auto getBulletManager() -> BulletManager& { return m_bulletMng; }

    private:
        static constexpr float PLAYER_OFFSET_Y = 100.0f;

        const Vector2F SPAWN_POSITION{
            static_cast<float>(constant::dimension::VIEWPORT_WIDTH) / 2.0f,
            static_cast<float>(constant::dimension::VIEWPORT_HEIGHT) - PLAYER_OFFSET_Y
        };

        SceneType m_sceneType;
        LevelScript m_script;
        BulletManager m_bulletMng;
        EnemyManager m_enemyMng;
        SignalBoard m_signals;
        TimelineRunner m_timeline;
        PlayerEntity m_player;
        TextEntity m_currentLivesText;
        SDL_Rect m_viewport;
        std::optional<Track> m_music;
        std::shared_ptr<Texture> m_backgroundImg;
        bool m_isPaused = false;
        EventManager::Subscription m_livesSubscription;

#ifndef NDEBUG
        std::filesystem::path m_watchedScriptPath;
        std::filesystem::file_time_type m_lastWriteTime{};
        std::uintmax_t m_lastFileSize = 0;
        void pollScriptChanges();
#endif
    };
}
