#include "level_script_parser.h"

#include <algorithm>
#include <format>
#include <optional>
#include <unordered_set>
#include <yaml-cpp/yaml.h>

namespace rgp {
    namespace {
        auto textureFromName(const std::string& name) -> TextureType {
            if (name == "enemy1_sprite" || name == "enemy_one") return TextureType::EnemyOneSprite;
            if (name == "player1_sprite" || name == "player_one") return TextureType::PlayerOneSprite;
            if (name == "player_bullet1" || name == "player_bullet") return TextureType::PlayerOneBulletSprite;
            if (name == "circle_bullet") return TextureType::CircleBulletSprite;
            if (name == "nareko" || name == "level_one_background") return TextureType::LevelOneBackground;
            throw LevelScriptError("Unknown sprite name: " + name);
        }

        auto audioFromName(const std::string& name) -> AudioType {
            if (name == "level1_music" || name == "level_one_music") return AudioType::LevelOneMusic;
            if (name == "menu_music") return AudioType::MenuMusic;
            if (name == "player_shoot") return AudioType::PlayerShoot;
            throw LevelScriptError("Unknown music name: " + name);
        }

        struct KeyValue {
            std::string key;
            YAML::Node value;
        };

        class ScriptParser {
        public:
            explicit ScriptParser(const std::string_view sourceName) : sourceName(sourceName) {}

            [[nodiscard]] auto parse(const std::string_view source) const -> LevelScript {
                YAML::Node root;
                try {
                    root = YAML::Load(std::string(source));
                } catch (const YAML::Exception& error) {
                    throw LevelScriptError(std::format("{}: {}", sourceName, error.what()));
                }

                if (!root || !root.IsMap()) fail(root, "Level script root must be a map");

                LevelScript script{};
                parseMeta(root["meta"], script.meta);
                script.types = parseTypes(root["types"]);
                if (!root["phases"]) fail(root, "Level script needs 'phases'");
                script.phases = parsePhases(root["phases"]);
                validateReferences(root, script);
                return script;
            }

        private:
            std::string_view sourceName;

            [[noreturn]] auto fail(const YAML::Node& node, const std::string& message) const -> void {
                if (node.Mark().is_null())
                    throw LevelScriptError(std::format("{}: {}", sourceName, message));

                throw LevelScriptError(std::format(
                    "{}:{}:{}: {}",
                    sourceName,
                    node.Mark().line + 1,
                    node.Mark().column + 1,
                    message));
            }

            auto singleEntry(const YAML::Node& node, const char* kind) const -> KeyValue {
                if (!node.IsMap() || node.size() != 1)
                    fail(node, std::format("Each {} must be a map with exactly one key", kind));

                const auto& entry = *node.begin();
                return {entry.first.as<std::string>(), entry.second};
            }

            template <typename T>
            static auto setIfPresent(const YAML::Node& node, const char* key, T& target) -> void {
                if (const auto value = node[key]) target = value.as<T>();
            }

            [[nodiscard]] auto parseVector2F(const YAML::Node& node) const -> Vector2F {
                if (!node.IsSequence() || node.size() != 2)
                    fail(node, "Expected [x, y] coordinates");
                return Vector2F{node[0].as<float>(), node[1].as<float>()};
            }

            [[nodiscard]] auto parseShootAim(const YAML::Node& node) const -> ShootAim {
                const auto aim = node.as<std::string>();
                if (aim == "fixed") return ShootAim::Fixed;
                if (aim == "player") return ShootAim::Player;
                fail(node, "Unknown shoot aim '" + aim + "' (expected 'fixed' or 'player')");
            }

            [[nodiscard]] auto parseMoveMode(const YAML::Node& node) const -> MoveMode {
                const auto mode = node.as<std::string>();
                if (mode == "linear") return MoveMode::Linear;
                if (mode == "homing") return MoveMode::Homing;
                fail(node, "Unknown moveToPlayer mode '" + mode + "' (expected 'linear' or 'homing')");
            }

            [[nodiscard]] auto parseShoot(const YAML::Node& node) const -> ShootParams {
                if (!node.IsMap()) fail(node, "Expected a map for 'shoot'");

                ShootParams params{};
                setIfPresent(node, "count", params.count);
                setIfPresent(node, "spread", params.spread);

                if (const auto aimNode = node["aim"]) {
                    params.aim = parseShootAim(aimNode);
                    if (params.aim == ShootAim::Player) params.angle = 0.0f;
                }

                if (const auto angleNode = node["angle"]) {
                    if (params.aim == ShootAim::Player)
                        fail(angleNode, "'shoot.angle' cannot be used with 'aim: player'");
                    params.angle = angleNode.as<float>();
                }

                setIfPresent(node, "speed", params.speed);
                setIfPresent(node, "timeAlive", params.timeAlive);
                setIfPresent(node, "times", params.times);
                setIfPresent(node, "interval", params.interval);

                if (params.count <= 0) fail(node, "'shoot.count' must be positive");
                if (params.times <= 0) fail(node, "'shoot.times' must be positive");
                if (params.interval < 0.0f) fail(node, "'shoot.interval' cannot be negative");
                if (params.speed < 0.0f) fail(node, "'shoot.speed' cannot be negative");

                return params;
            }

            [[nodiscard]] auto parseWaitAction(const YAML::Node& node) const -> Action {
                const auto duration = node.as<float>();
                if (duration < 0.0f) fail(node, "'wait' cannot be negative");
                return Action{.kind = ActionKind::Wait, .duration = duration};
            }

            [[nodiscard]] auto parseMoveToAction(const YAML::Node& node) const -> Action {
                if (!node.IsMap()) fail(node, "Expected a map for 'moveTo'");
                if (!node["to"] || !node["duration"])
                    fail(node, "'moveTo' needs 'to' and 'duration'");

                const auto target = parseVector2F(node["to"]);
                const auto duration = node["duration"].as<float>();
                if (duration <= 0.0f) fail(node, "'moveTo.duration' must be positive");

                return Action{.kind = ActionKind::MoveTo, .duration = duration, .target = target};
            }

            [[nodiscard]] auto parseMoveToPlayerAction(const YAML::Node& node) const -> Action {
                if (!node.IsMap()) fail(node, "Expected a map for 'moveToPlayer'");

                auto mode = MoveMode::Linear;
                if (const auto modeNode = node["mode"]) mode = parseMoveMode(modeNode);

                if (mode == MoveMode::Linear) {
                    if (!node["duration"]) fail(node, "Linear 'moveToPlayer' needs 'duration'");
                    const auto duration = node["duration"].as<float>();
                    if (duration <= 0.0f)
                        fail(node["duration"], "'moveToPlayer.duration' must be positive");
                    if (node["speed"])
                        fail(node["speed"], "'moveToPlayer.speed' is only valid with 'mode: homing'");
                    return Action{.kind = ActionKind::MoveToPlayer, .duration = duration, .moveMode = MoveMode::Linear};
                }

                if (!node["speed"] || !node["timeout"])
                    fail(node, "Homing 'moveToPlayer' needs 'speed' and 'timeout'");
                const auto speed = node["speed"].as<float>();
                const auto timeout = node["timeout"].as<float>();
                if (speed <= 0.0f) fail(node["speed"], "'moveToPlayer.speed' must be positive");
                if (timeout <= 0.0f) fail(node["timeout"], "'moveToPlayer.timeout' must be positive");
                if (node["duration"])
                    fail(node["duration"], "'moveToPlayer.duration' is only valid with 'mode: linear'");
                return Action{
                    .kind = ActionKind::MoveToPlayer,
                    .duration = timeout,
                    .moveMode = MoveMode::Homing,
                    .speed = speed,
                };
            }

            [[nodiscard]] auto parseAction(const YAML::Node& node) const -> Action {
                const auto [key, value] = singleEntry(node, "action");

                if (key == "wait") return parseWaitAction(value);
                if (key == "moveTo") return parseMoveToAction(value);
                if (key == "moveToPlayer") return parseMoveToPlayerAction(value);
                if (key == "shoot") {
                    return Action{.kind = ActionKind::Shoot, .shoot = parseShoot(value)};
                }
                if (key == "despawn") return Action{.kind = ActionKind::Despawn};
                if (key == "emit") return Action{.kind = ActionKind::Emit, .signal = value.as<std::string>()};
                if (key == "waitSignal") return Action{.kind = ActionKind::WaitSignal, .signal = value.as<std::string>()};
                if (key == "dialogue") {
                    return Action{.kind = ActionKind::WaitSignal, .signal = value.as<std::string>() + "_done"};
                }

                fail(node, "Unknown action: " + key);
            }

            [[nodiscard]] auto parseActions(const YAML::Node& node) const -> std::vector<Action> {
                std::vector<Action> actions;
                if (!node) return actions;
                if (!node.IsSequence()) fail(node, "Expected a sequence of actions");

                actions.reserve(node.size());
                for (const auto& item : node)
                    actions.push_back(parseAction(item));
                return actions;
            }

            [[nodiscard]] auto parseSpawn(const YAML::Node& node) const -> EnemySpawn {
                if (!node.IsMap()) fail(node, "Expected a map for an enemy spawn");
                if (!node["type"]) fail(node, "Enemy spawn needs 'type'");
                if (!node["position"]) fail(node, "Enemy spawn needs 'position'");

                EnemySpawn spawn{};
                spawn.type = node["type"].as<std::string>();
                spawn.position = parseVector2F(node["position"]);
                if (const auto id = node["id"]) spawn.id = id.as<std::string>();
                setIfPresent(node, "persist", spawn.persist);
                spawn.actions = parseActions(node["actions"]);

                float delay = 0.0f;
                setIfPresent(node, "delay", delay);
                if (delay < 0.0f) fail(node["delay"], "'delay' cannot be negative");
                if (delay > 0.0f) {
                    spawn.actions.insert(
                        spawn.actions.begin(),
                        Action{.kind = ActionKind::Wait, .duration = delay});
                }

                return spawn;
            }

            [[nodiscard]] auto parseCondition(const YAML::Node& node) const -> Condition {
                const auto [key, value] = singleEntry(node, "condition");

                if (key == "time") {
                    const auto time = value.as<float>();
                    if (time < 0.0f) fail(value, "'time' cannot be negative");
                    return Condition{.kind = ConditionKind::TimeElapsed, .time = time};
                }
                if (key == "enemiesCleared") {
                    if (!value.as<bool>()) fail(value, "'enemiesCleared' only supports true");
                    return Condition{.kind = ConditionKind::EnemiesCleared};
                }
                if (key == "signal")
                    return Condition{.kind = ConditionKind::SignalRaised, .signal = value.as<std::string>()};
                if (key == "bossHpZero")
                    return Condition{.kind = ConditionKind::BossHpZero, .target = value.as<std::string>()};

                fail(node, "Unknown condition: " + key);
            }

            [[nodiscard]] auto parseConditions(const YAML::Node& node) const -> std::vector<Condition> {
                std::vector<Condition> conditions;
                if (!node) return conditions;
                if (!node.IsSequence()) fail(node, "Expected a sequence for 'until'");

                conditions.reserve(node.size());
                for (const auto& conditionNode : node)
                    conditions.push_back(parseCondition(conditionNode));
                return conditions;
            }

            [[nodiscard]] auto parseSpawns(const YAML::Node& node) const -> std::vector<EnemySpawn> {
                std::vector<EnemySpawn> spawns;
                if (!node) return spawns;
                if (!node.IsSequence()) fail(node, "Expected a sequence for 'spawn'");

                spawns.reserve(node.size());
                for (const auto& spawnNode : node)
                    spawns.push_back(parseSpawn(spawnNode));
                return spawns;
            }

            auto validateCue(const YAML::Node& node, const Cue& cue) const -> void {
                const bool hasSpawns = !cue.spawns.empty();
                const bool hasActions = !cue.actions.empty();

                if (hasSpawns && hasActions)
                    fail(node, "A cue cannot have both 'spawn' and 'actions'; attach actions to spawn entries or use target");
                if (cue.target && !hasSpawns && !hasActions)
                    fail(node, "A cue with 'target' needs 'actions'");
                if (!cue.target && hasActions)
                    fail(node, "A cue with 'actions' needs 'target'");
            }

            [[nodiscard]] auto parseCue(const YAML::Node& node) const -> Cue {
                if (!node.IsMap()) fail(node, "Expected a map for a cue");

                Cue cue{};
                setIfPresent(node, "at", cue.at);
                if (cue.at < 0.0f) fail(node, "'at' cannot be negative");
                if (const auto target = node["target"]) cue.target = target.as<std::string>();
                cue.spawns = parseSpawns(node["spawn"]);
                cue.actions = parseActions(node["actions"]);
                validateCue(node, cue);
                return cue;
            }

            [[nodiscard]] auto parseCues(const YAML::Node& node) const -> std::vector<Cue> {
                std::vector<Cue> cues;
                if (!node) return cues;
                if (!node.IsSequence()) fail(node, "Expected a sequence for 'cues'");

                cues.reserve(node.size());
                for (const auto& cueNode : node)
                    cues.push_back(parseCue(cueNode));
                return cues;
            }

            auto parsePhaseEnd(const YAML::Node& node, PhaseEnd& end) const -> void {
                if (!node) return;
                if (!node.IsMap()) fail(node, "Expected a map for 'onEnd'");
                setIfPresent(node, "clearBullets", end.clearBullets);
                setIfPresent(node, "clearEnemies", end.clearEnemies);
            }

            [[nodiscard]] auto parseBossBar(const YAML::Node& node) const -> std::optional<BossBar> {
                if (!node) return std::nullopt;
                if (!node.IsMap() || !node["target"] || !node["hp"] || !node["time"])
                    fail(node, "'bossBar' needs 'target', 'hp' and 'time'");

                BossBar bar{
                    .target = node["target"].as<std::string>(),
                    .hp = node["hp"].as<int>(),
                    .time = node["time"].as<float>(),
                };
                if (bar.hp <= 0) fail(node, "'bossBar.hp' must be positive");
                return bar;
            }

            [[nodiscard]] auto parsePhase(const YAML::Node& node, const size_t phaseIndex) const -> Phase {
                if (!node.IsMap()) fail(node, "Expected a map for a phase");

                Phase phase{};
                phase.id = node["id"] ? node["id"].as<std::string>() : std::format("phase_{}", phaseIndex + 1);
                setIfPresent(node, "worldPaused", phase.worldPaused);
                phase.cues = parseCues(node["cues"]);
                phase.until = parseConditions(node["until"]);
                parsePhaseEnd(node["onEnd"], phase.onEnd);
                phase.bossBar = parseBossBar(node["bossBar"]);
                return phase;
            }

            [[nodiscard]] auto parsePhases(const YAML::Node& node) const -> std::vector<Phase> {
                if (!node.IsSequence() || node.size() == 0)
                    fail(node, "'phases' must be a non-empty sequence");

                std::vector<Phase> phases;
                phases.reserve(node.size());
                for (size_t i = 0; i < node.size(); ++i) {
                    Phase phase = parsePhase(node[i], i);
                    std::ranges::stable_sort(phase.cues, [](const Cue& left, const Cue& right) {
                        return left.at < right.at;
                    });
                    phases.push_back(std::move(phase));
                }
                return phases;
            }

            [[nodiscard]] auto parseEnemyType(const YAML::Node& node, const std::string& name) const -> EnemyTypeDef {
                if (!node.IsMap() || !node["sprite"])
                    fail(node, "Enemy type '" + name + "' needs 'sprite'");

                EnemyTypeDef def{};
                def.texture = textureFromName(node["sprite"].as<std::string>());
                setIfPresent(node, "hp", def.hp);
                if (def.hp <= 0) fail(node, "Enemy type '" + name + "' hp must be positive");
                return def;
            }

            [[nodiscard]] auto parseTypes(const YAML::Node& node) const -> std::unordered_map<std::string, EnemyTypeDef> {
                std::unordered_map<std::string, EnemyTypeDef> types;
                if (!node) return types;
                if (!node.IsMap()) fail(node, "Expected a map for 'types'");

                for (const auto& entry : node) {
                    const auto name = entry.first.as<std::string>();
                    types.emplace(name, parseEnemyType(entry.second, name));
                }
                return types;
            }

            auto parseMeta(const YAML::Node& node, LevelMeta& meta) const -> void {
                if (!node) return;
                if (!node.IsMap()) fail(node, "Expected a map for 'meta'");
                if (const auto background = node["background"])
                    meta.background = textureFromName(background.as<std::string>());
                if (const auto music = node["music"])
                    meta.music = audioFromName(music.as<std::string>());
            }

            auto validateReferences(const YAML::Node& root, const LevelScript& script) const -> void {
                for (size_t i = 0; i + 1 < script.phases.size(); ++i) {
                    if (script.phases[i].until.empty())
                        fail(root, std::format(
                            "Phase '{}' needs 'until' (only the last phase may omit it)",
                            script.phases[i].id));
                }

                const auto declaredIds = collectDeclaredIds(root, script);

                for (const auto& phase : script.phases) {
                    for (const auto& cue : phase.cues) {
                        if (cue.target && !declaredIds.contains(*cue.target))
                            fail(root, "Cue targets unknown enemy id '" + *cue.target + "'");
                    }
                    for (const auto& condition : phase.until) {
                        if (condition.kind == ConditionKind::BossHpZero && !declaredIds.contains(condition.target))
                            fail(root, "bossHpZero targets unknown enemy id '" + condition.target + "'");
                    }
                    if (phase.bossBar && !declaredIds.contains(phase.bossBar->target))
                        fail(root, "bossBar targets unknown enemy id '" + phase.bossBar->target + "'");
                }
            }

            // must run after all phases are parsed, since cues may reference enemies from other phases
            [[nodiscard]] auto collectDeclaredIds(const YAML::Node& root, const LevelScript& script) const
            -> std::unordered_set<std::string> {
                std::unordered_set<std::string> declaredIds;
                for (const auto& phase : script.phases) {
                    for (const auto& cue : phase.cues) {
                        for (const auto& spawn : cue.spawns) {
                            if (!script.types.contains(spawn.type))
                                fail(root, "Unknown enemy type '" + spawn.type + "'");
                            if (spawn.id && !declaredIds.insert(*spawn.id).second)
                                fail(root, "Enemy id '" + *spawn.id + "' is declared more than once");
                        }
                    }
                }
                return declaredIds;
            }
        };
    }

    auto parseLevelScript(const std::string_view source, const std::string_view sourceName) -> LevelScript {
        return ScriptParser(sourceName).parse(source);
    }
}
