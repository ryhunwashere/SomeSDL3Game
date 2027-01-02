#pragma once

#include <cstdint> // do not remove

#include <optional>
#include <stdexcept>
#include <string>
#include <unordered_map>
#include <vector>

#include "../enum/enum_audio_type.h"
#include "../enum/enum_texture_type.h"
#include "../type/type_vector2f.h"

namespace rgp {
    class LevelScriptError final : public std::runtime_error {
    public:
        using std::runtime_error::runtime_error;
    };

    enum class LevelId : uint8_t { LevelOne, Count };

    struct EnemyTypeDef {
        TextureType texture = TextureType::EnemyOneSprite;
        int hp = 1;
    };

    enum class ShootAim : uint8_t { Fixed, Player };

    struct ShootParams {
        int count = 1;
        float spread = 0.0f;
        ShootAim aim = ShootAim::Fixed;
        float angle = 90.0f;
        float speed = 200.0f;
        float timeAlive = 5.0f;
        int times = 1;
        float interval = 0.2f;
    };

    enum class ActionKind : uint8_t { Wait, MoveTo, MoveToPlayer, Shoot, Despawn, Emit, WaitSignal };
    enum class MoveMode : uint8_t { Linear, Homing };

    struct Action {
        ActionKind kind = ActionKind::Wait;
        float duration = 0.0f;
        Vector2F target{};
        MoveMode moveMode = MoveMode::Linear;
        float speed = 200.0f;
        ShootParams shoot{};
        std::string signal;
    };

    enum class ConditionKind : uint8_t { TimeElapsed, EnemiesCleared, SignalRaised, BossHpZero };

    struct Condition {
        ConditionKind kind = ConditionKind::TimeElapsed;
        float time = 0.0f;
        std::string signal;
        std::string target;
    };

    struct EnemySpawn {
        std::optional<std::string> id;
        std::string type;
        Vector2F position{};
        bool persist = false;
        std::vector<Action> actions;
    };

    struct Cue {
        float at = 0.0f;
        std::optional<std::string> target;
        std::vector<EnemySpawn> spawns;
        std::vector<Action> actions;
    };

    struct PhaseEnd {
        bool clearBullets = false;
        bool clearEnemies = false;
    };

    struct BossBar {
        std::string target;
        int hp = 1;
        float time = 0.0f;
    };

    struct Phase {
        std::string id;
        bool worldPaused = false;
        std::vector<Cue> cues;
        std::vector<Condition> until;
        PhaseEnd onEnd{};
        std::optional<BossBar> bossBar;
    };

    struct LevelMeta {
        std::optional<TextureType> background;
        std::optional<AudioType> music;
    };

    struct LevelScript {
        LevelMeta meta;
        std::unordered_map<std::string, EnemyTypeDef> types;
        std::vector<Phase> phases;
    };
}
