#pragma once

#include <memory>
#include <string_view>
#include <vector>

#include "interface/interface_drawable.h"
#include "../entity/entity_enemy.h"

namespace rgp {
    class BulletManager;
    class SignalBoard;
    class GameContext;

    class EnemyManager final : public IDrawable {
    public:
        EnemyManager(GameContext& ctx, BulletManager& bulletManager);
        ~EnemyManager() override = default;

        auto spawn(const EnemySpawn& spawn, const EnemyTypeDef& type) -> EnemyEntity*;
        [[nodiscard]] auto find(std::string_view id) const -> EnemyEntity*;
        static void addActions(EnemyEntity& enemy, std::vector<Action> actions);

        void fixedUpdate(float fixedDt, SignalBoard& signals, Vector2F playerPosition);
        void resolvePlayerBulletHits(BulletManager& bulletManager) const;
        void clear(bool keepPersistent);
        void draw(float alpha) override;

        [[nodiscard]] auto count() const -> size_t;
        [[nodiscard]] auto empty() const -> bool { return count() == 0; }

    private:
        GameContext& m_ctx;
        BulletManager& m_bulletManager;
        std::vector<std::unique_ptr<EnemyEntity>> m_enemies;
    };
}
