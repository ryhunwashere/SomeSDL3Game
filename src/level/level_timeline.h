#pragma once

#include <optional>

#include "level_script.h"
#include "level_signal.h"

namespace rgp {
    class EnemyManager;
    class BulletManager;

    struct BossBarStatus {
        int hp = 0;
        int maxHp = 0;
        float remainingTime = 0.0f;
    };

    class TimelineRunner {
    public:
        TimelineRunner(
            const LevelScript& script,
            EnemyManager& enemyManager,
            BulletManager& bulletManager,
            SignalBoard& signals);

        void fixedUpdate(float fixedDt);
        void restart();

        [[nodiscard]] auto isWorldPaused() const -> bool;
        [[nodiscard]] auto isFinished() const -> bool { return m_finished; }
        [[nodiscard]] auto getPhaseId() const -> const std::string&;
        [[nodiscard]] auto getBossBar() const -> std::optional<BossBarStatus>;

    private:
        void startPhase(size_t phaseIndex);
        void finishPhase();
        void processCue(const Cue& cue) const;
        [[nodiscard]] auto isConditionMet(const Condition& condition) const -> bool;

        const LevelScript& m_script;
        EnemyManager& m_enemyManager;
        BulletManager& m_bulletManager;
        SignalBoard& m_signals;

        size_t m_phaseIndex = 0;
        size_t m_cueIndex = 0;
        float m_phaseElapsed = 0.0f;
        bool m_finished = false;
    };
}
