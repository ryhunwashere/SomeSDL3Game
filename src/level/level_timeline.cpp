#include "level_timeline.h"

#include "../manager/manager_bullet.h"
#include "../manager/manager_enemy.h"

rgp::TimelineRunner::TimelineRunner(
    const LevelScript& script,
    EnemyManager& enemyManager,
    BulletManager& bulletManager,
    SignalBoard& signals)
    : m_script(script),
      m_enemyManager(enemyManager),
      m_bulletManager(bulletManager),
      m_signals(signals) {
    if (!m_script.phases.empty()) startPhase(0);
    else m_finished = true;
}

void rgp::TimelineRunner::restart() {
    m_finished = false;
    if (!m_script.phases.empty()) startPhase(0);
}

void rgp::TimelineRunner::startPhase(const size_t phaseIndex) {
    m_phaseIndex = phaseIndex;
    m_cueIndex = 0;
    m_phaseElapsed = 0.0f;

    if (const auto& phase = m_script.phases[phaseIndex]; phase.bossBar) {
        if (auto* boss = m_enemyManager.find(phase.bossBar->target))
            boss->resetForPhase(phase.bossBar->hp);
    }
}

void rgp::TimelineRunner::finishPhase() {
    const auto& phase = m_script.phases[m_phaseIndex];

    if (phase.onEnd.clearBullets) m_bulletManager.clearEnemyBullets();
    if (phase.onEnd.clearEnemies) m_enemyManager.clear(true);

    if (m_phaseIndex + 1 < m_script.phases.size()) {
        startPhase(m_phaseIndex + 1);
    } else {
        m_finished = true;
    }
}

void rgp::TimelineRunner::fixedUpdate(const float fixedDt) {
    if (m_finished) return;

    const auto& phase = m_script.phases[m_phaseIndex];
    m_phaseElapsed += fixedDt;

    while (m_cueIndex < phase.cues.size() && phase.cues[m_cueIndex].at <= m_phaseElapsed)
        processCue(phase.cues[m_cueIndex++]);

    if (phase.until.empty()) {
        if (const bool isLastPhase = m_phaseIndex + 1 == m_script.phases.size();
            isLastPhase && m_cueIndex >= phase.cues.size() && m_enemyManager.empty()) {
            m_finished = true;
        }
        return;
    }

    for (const auto& condition : phase.until) {
        if (!isConditionMet(condition)) continue;
        finishPhase();
        return;
    }
}

void rgp::TimelineRunner::processCue(const Cue& cue) const {
    if (!cue.spawns.empty()) {
        for (const auto& spawn : cue.spawns) {
            const auto typeIt = m_script.types.find(spawn.type);
            if (typeIt == m_script.types.end()) continue;
            m_enemyManager.spawn(spawn, typeIt->second);
        }
        return;
    }

    if (cue.target) {
        if (auto* enemy = m_enemyManager.find(*cue.target))
            EnemyManager::addActions(*enemy, cue.actions);
    }
}

auto rgp::TimelineRunner::isConditionMet(const Condition& condition) const -> bool {
    switch (condition.kind) {
        case ConditionKind::TimeElapsed:
            return m_phaseElapsed >= condition.time;
        case ConditionKind::EnemiesCleared: {
            const auto& phase = m_script.phases[m_phaseIndex];
            return m_cueIndex >= phase.cues.size() && m_enemyManager.empty();
        }
        case ConditionKind::SignalRaised:
            return m_signals.has(condition.signal);
        case ConditionKind::BossHpZero: {
            const auto* boss = m_enemyManager.find(condition.target);
            return boss != nullptr && boss->getHp() <= 0;
        }
    }
    return false;
}

auto rgp::TimelineRunner::isWorldPaused() const -> bool {
    if (m_finished || m_phaseIndex >= m_script.phases.size()) return false;
    return m_script.phases[m_phaseIndex].worldPaused;
}

auto rgp::TimelineRunner::getPhaseId() const -> const std::string& {
    static constexpr std::string empty;
    if (m_finished || m_phaseIndex >= m_script.phases.size()) return empty;
    return m_script.phases[m_phaseIndex].id;
}

auto rgp::TimelineRunner::getBossBar() const -> std::optional<BossBarStatus> {
    if (m_finished || m_phaseIndex >= m_script.phases.size()) return std::nullopt;

    const auto& phase = m_script.phases[m_phaseIndex];
    if (!phase.bossBar) return std::nullopt;

    const auto* boss = m_enemyManager.find(phase.bossBar->target);
    if (!boss) return std::nullopt;

    return BossBarStatus{
        .hp = boss->getHp(),
        .maxHp = phase.bossBar->hp,
        .remainingTime = phase.bossBar->time - m_phaseElapsed,
    };
}
