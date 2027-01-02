#pragma once

#include <optional>
#include <string>
#include <vector>

#include "entity_character.h"
#include "../level/level_script.h"

namespace rgp {
    class SignalBoard;

    class EnemyEntity final : public CharacterEntity {
    public:
        EnemyEntity(
            GameContext& ctx,
            BulletManager& bulletManager,
            TextureType textureType,
            int hp,
            std::optional<std::string> id,
            bool persist);

        void fixedUpdate(float fixedDt) override;
        void draw(float alpha) override;

        void addJob(std::vector<Action> actions);
        void tick(float fixedDt, SignalBoard& signals, Vector2F playerPosition);
        void takeDamage(int amount);
        void resetForPhase(int hp);
        void syncPrevious();

        [[nodiscard]] auto getId() const -> const std::optional<std::string>& { return m_id; }
        [[nodiscard]] auto isAlive() const -> bool { return m_alive; }
        [[nodiscard]] auto isPersistent() const -> bool { return m_persist; }
        [[nodiscard]] auto getHp() const -> int { return m_hp; }

    protected:
        void updatePosition(float dt) override {}
        void updateShooting(float dt) override {}

    private:
        struct Job {
            std::vector<Action> actions;
            size_t index = 0;
            float elapsed = 0.0f;
            float fireTimer = 0.0f;
            int fired = 0;
            bool started = false;
            Vector2F startPosition{};
            Vector2F targetPosition{};
        };

        static void advance(Job& job) ;
        void fireVolley(const ShootParams& params, Vector2F playerPosition) const;
        auto executeAction(Job& job, const Action& action, float fixedDt, SignalBoard& signals, Vector2F playerPosition) -> void;

        std::optional<std::string> m_id;
        bool m_persist = false;
        bool m_alive = true;
        int m_hp = 1;
        std::vector<Job> m_jobs;
    };
}
