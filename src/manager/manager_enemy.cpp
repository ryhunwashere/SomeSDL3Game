#include "manager_enemy.h"

#include <algorithm>

#include "../game_context.h"
#include "../level/level_signal.h"
#include "../util/util_intersect.h"
#include "manager_bullet.h"

rgp::EnemyManager::EnemyManager(GameContext& ctx, BulletManager& bulletManager)
    : m_ctx(ctx), m_bulletManager(bulletManager) {}

auto rgp::EnemyManager::spawn(const EnemySpawn& spawn, const EnemyTypeDef& type) -> EnemyEntity* {
    auto enemy = std::make_unique<EnemyEntity>(
        m_ctx,
        m_bulletManager,
        type.texture,
        type.hp,
        spawn.id,
        spawn.persist);
    enemy->setPosition(spawn.position);
    enemy->syncPrevious();
    enemy->addJob(spawn.actions);

    auto* rawPointer = enemy.get();
    m_enemies.push_back(std::move(enemy));
    return rawPointer;
}

auto rgp::EnemyManager::find(const std::string_view id) const -> EnemyEntity* {
    for (const auto& enemy : m_enemies) {
        if (enemy->getId() && *enemy->getId() == id) return enemy.get();
    }
    return nullptr;
}

void rgp::EnemyManager::addActions(EnemyEntity& enemy, std::vector<Action> actions) {
    enemy.addJob(std::move(actions));
}

void rgp::EnemyManager::fixedUpdate(const float fixedDt, SignalBoard& signals, const Vector2F playerPosition) {
    for (const auto& enemy : m_enemies)
        enemy->tick(fixedDt, signals, playerPosition);

    std::erase_if(m_enemies, [](const std::unique_ptr<EnemyEntity>& enemy) -> bool {
        return !enemy->isAlive() && !enemy->isPersistent();
    });
}

void rgp::EnemyManager::resolvePlayerBulletHits(BulletManager& bulletManager) const {
    auto bullets = bulletManager.getPlayerBullets();

    for (size_t i = 0; i < bullets.size(); ) {
        const auto& bullet = bullets[i];
        bool hit = false;

        for (const auto& enemy : m_enemies) {
            if (!enemy->isAlive()) continue;
            if (!util::intersect::hasIntersection(enemy->getFRect(), bullet.collider)) continue;

            enemy->takeDamage(1);
            hit = true;
            break;
        }

        if (hit) {
            bulletManager.removePlayerBullet(i);
            bullets = bulletManager.getPlayerBullets();
            continue;
        }
        ++i;
    }
}

void rgp::EnemyManager::clear(const bool keepPersistent) {
    std::erase_if(m_enemies, [keepPersistent](const std::unique_ptr<EnemyEntity>& enemy) -> bool {
        return !keepPersistent || !enemy->isPersistent();
    });
}

void rgp::EnemyManager::draw(const float alpha) {
    for (const auto& enemy : m_enemies)
        enemy->draw(alpha);
}

auto rgp::EnemyManager::count() const -> size_t {
    size_t alive = 0;
    for (const auto& enemy : m_enemies) {
        if (enemy->isAlive()) ++alive;
    }
    return alive;
}
