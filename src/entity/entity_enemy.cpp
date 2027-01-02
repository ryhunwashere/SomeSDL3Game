#include "entity_enemy.h"

#include <algorithm>
#include <cmath>
#include <numbers>
#include <utility>

#include "../constant/constant.h"
#include "../level/level_signal.h"

namespace {
    constexpr float BULLET_COLLIDER_SCALE = 0.7f;
}

rgp::EnemyEntity::EnemyEntity(
    GameContext& ctx,
    BulletManager& bulletManager,
    const TextureType textureType,
    const int hp,
    std::optional<std::string> id,
    const bool persist)
:   CharacterEntity(ctx, bulletManager, textureType),
    m_id(std::move(id)),
    m_persist(persist),
    m_hp(hp) {}

void rgp::EnemyEntity::syncPrevious() {
    m_prevX = m_x;
    m_prevY = m_y;
}

void rgp::EnemyEntity::addJob(std::vector<Action> actions) {
    if (actions.empty()) return;
    Job job{};
    job.actions = std::move(actions);
    m_jobs.push_back(std::move(job));
}

void rgp::EnemyEntity::takeDamage(const int amount) {
    if (!m_alive) return;
    m_hp -= amount;
    if (m_hp <= 0) {
        m_hp = 0;
        m_alive = false;
        m_jobs.clear();
    }
}

void rgp::EnemyEntity::resetForPhase(const int hp) {
    m_hp = hp;
    m_alive = true;
    m_jobs.clear();
}

void rgp::EnemyEntity::fixedUpdate(const float) {}

void rgp::EnemyEntity::tick(const float fixedDt, SignalBoard& signals, const Vector2F playerPosition) {
    m_prevX = m_x;
    m_prevY = m_y;

    if (!m_alive) return;

    for (auto& job : m_jobs) {
        if (job.index >= job.actions.size()) continue;

        // Advance through actions that complete immediately (zero-duration etc).
        size_t safety = 0;
        while (job.index < job.actions.size() && safety < job.actions.size() * 4) {
            const size_t before = job.index;
            executeAction(job, job.actions[job.index], fixedDt, signals, playerPosition);
            if (job.index == before) break;
            ++safety;
        }
    }

    if (!m_alive) {
        m_jobs.clear();
        return;
    }

    std::erase_if(m_jobs, [](const Job& job) -> bool {
        return job.index >= job.actions.size();
    });
}

auto rgp::EnemyEntity::executeAction(
    Job& job,
    const Action& action,
    const float fixedDt,
    SignalBoard& signals,
    const Vector2F playerPosition) -> void {
    switch (action.kind) {
        case ActionKind::Wait: {
            job.elapsed += fixedDt;
            if (job.elapsed >= action.duration) advance(job);
            break;
        }
        case ActionKind::MoveTo: {
            if (!job.started) {
                job.started = true;
                job.startPosition = getPosition();
            }
            job.elapsed += fixedDt;
            const float t = std::clamp(job.elapsed / action.duration, 0.0f, 1.0f);
            setPosition(Vector2F{
                std::lerp(job.startPosition.x, action.target.x, t),
                std::lerp(job.startPosition.y, action.target.y, t)
            });
            if (t >= 1.0f) advance(job);
            break;
        }
        case ActionKind::MoveToPlayer: {
            if (!job.started) {
                job.started = true;
                job.startPosition = getPosition();
                job.targetPosition = playerPosition;
            }
            job.elapsed += fixedDt;
            if (action.moveMode == MoveMode::Linear) {
                const float t = std::clamp(job.elapsed / action.duration, 0.0f, 1.0f);
                const auto startCenter = Vector2F{
                    job.startPosition.x + getWidth() / 2.0f,
                    job.startPosition.y + getHeight() / 2.0f
                };
                const float x = std::lerp(startCenter.x, job.targetPosition.x, t);
                const float y = std::lerp(startCenter.y, job.targetPosition.y, t);
                setPosition({x - getWidth() / 2.0f, y - getHeight() / 2.0f});
                if (t >= 1.0f) advance(job);
            } else {
                const auto center = getCenter();
                const float dx = playerPosition.x - center.x;
                const float dy = playerPosition.y - center.y;
                const float distance = std::sqrt(dx * dx + dy * dy);
                const float step = std::min(action.speed * fixedDt, distance);
                if (distance > 0.0f) {
                    const float nx = dx / distance;
                    const float ny = dy / distance;
                    setPosition({
                        getX() + nx * step,
                        getY() + ny * step
                    });
                }
                if (job.elapsed >= action.duration) advance(job);
            }
            break;
        }
        case ActionKind::Shoot: {
            if (!job.started) {
                job.started = true;
                fireVolley(action.shoot, playerPosition);
                job.fired = 1;
                job.fireTimer = action.shoot.interval;
                if (job.fired >= action.shoot.times) advance(job);
            } else {
                job.fireTimer -= fixedDt;
                if (job.fireTimer <= 0.0f) {
                    fireVolley(action.shoot, playerPosition);
                    ++job.fired;
                    job.fireTimer += action.shoot.interval;
                    if (job.fired >= action.shoot.times) advance(job);
                }
            }
            break;
        }
        case ActionKind::Despawn: {
            m_alive = false;
            job.index = job.actions.size();
            break;
        }
        case ActionKind::Emit: {
            signals.set(action.signal);
            advance(job);
            break;
        }
        case ActionKind::WaitSignal: {
            if (signals.has(action.signal)) advance(job);
            break;
        }
    }
}

void rgp::EnemyEntity::advance(Job& job) {
    ++job.index;
    job.elapsed = 0.0f;
    job.fireTimer = 0.0f;
    job.fired = 0;
    job.started = false;
}

void rgp::EnemyEntity::fireVolley(const ShootParams& params, const Vector2F playerPosition) const {
    const auto bulletTexture = m_ctx.getTextureManager().getTexture(TextureType::CircleBulletSprite);
    BulletEntity bullet(bulletTexture, 0.0, params.timeAlive, params.speed, BulletBehaviour::Linear);
    bullet.collider.r *= BULLET_COLLIDER_SCALE;

    const auto center = getCenter();
    float baseAngle = params.angle;
    if (params.aim == ShootAim::Player) {
        const float dx = playerPosition.x - center.x;
        const float dy = playerPosition.y - center.y;
        baseAngle = static_cast<float>(std::atan2(dy, dx) * (180.0 / std::numbers::pi));
    }

    const float halfWidth = bullet.getWidth() / 2.0f;
    const float halfHeight = bullet.getHeight() / 2.0f;

    for (int i = 0; i < params.count; ++i) {
        const float offset = params.count == 1
            ? 0.0f
            : -params.spread / 2.0f + params.spread * static_cast<float>(i) / static_cast<float>(params.count - 1);

        BulletEntity spawned = bullet;
        spawned.angle = static_cast<double>(baseAngle + offset);
        m_bulletMng.spawnEnemyBullet(spawned, {center.x - halfWidth, center.y - halfHeight});
    }
}

void rgp::EnemyEntity::draw(const float alpha) {
    if (!m_alive) return;

    const float renderX = std::lerp(m_prevX, m_x, alpha);
    const float renderY = std::lerp(m_prevY, m_y, alpha);

    const SDL_FRect destRect{
        .x = renderX,
        .y = renderY,
        .w = getWidth(),
        .h = getHeight()
    };

    m_ctx.getRendererEngine().drawTexture(&destRect, m_texturePtr->getTexturePtr());
}
