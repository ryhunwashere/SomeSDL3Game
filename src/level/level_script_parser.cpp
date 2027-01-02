#include "level_script_parser.h"

#include <algorithm>
#include <format>
#include <yaml-cpp/yaml.h>

namespace rgp {
    namespace {
        auto fail(const YAML::Node& node, const std::string_view sourceName, const std::string& message) -> void {
            if (node.Mark().is_null())
                throw LevelScriptError(std::format("{}: {}", sourceName, message));

            throw LevelScriptError(std::format(
                "{}:{}:{}: {}",
                sourceName,
                node.Mark().line + 1,
                node.Mark().column + 1,
                message));
        }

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

        auto parseVector2F(const YAML::Node& node, const std::string_view sourceName) -> Vector2F {
            if (!node.IsSequence() || node.size() != 2)
                fail(node, sourceName, "Expected [x, y] coordinates");
            return Vector2F{node[0].as<float>(), node[1].as<float>()};
        }

        auto parseShoot(const YAML::Node& node, const std::string_view sourceName) -> ShootParams {
            if (!node.IsMap()) fail(node, sourceName, "Expected a map for 'shoot'");

            ShootParams params{};
            if (node["count"]) params.count = node["count"].as<int>();
            if (node["spread"]) params.spread = node["spread"].as<float>();
            if (node["aim"]) {
                const auto aim = node["aim"].as<std::string>();
                if (aim == "fixed") params.aim = ShootAim::Fixed;
                else if (aim == "player") params.aim = ShootAim::Player;
                else fail(node["aim"], sourceName, "Unknown shoot aim '" + aim + "' (expected 'fixed' or 'player')");
                if (params.aim == ShootAim::Player) params.angle = 0.0f;
            }
            if (node["angle"]) {
                if (params.aim == ShootAim::Player)
                    fail(node["angle"], sourceName, "'shoot.angle' cannot be used with 'aim: player'");
                params.angle = node["angle"].as<float>();
            }
            if (node["speed"]) params.speed = node["speed"].as<float>();
            if (node["timeAlive"]) params.timeAlive = node["timeAlive"].as<float>();
            if (node["times"]) params.times = node["times"].as<int>();
            if (node["interval"]) params.interval = node["interval"].as<float>();

            if (params.count <= 0) fail(node, sourceName, "'shoot.count' must be positive");
            if (params.times <= 0) fail(node, sourceName, "'shoot.times' must be positive");
            if (params.interval < 0.0f) fail(node, sourceName, "'shoot.interval' cannot be negative");
            if (params.speed < 0.0f) fail(node, sourceName, "'shoot.speed' cannot be negative");

            return params;
        }

        auto parseAction(const YAML::Node& node, const std::string_view sourceName) -> Action {
            if (!node.IsMap() || node.size() != 1)
                fail(node, sourceName, "Each action must be a map with exactly one key");

            const auto& entry = node.begin();
            const auto key = entry->first.as<std::string>();
            const auto& value = entry->second;

            Action action{};
            if (key == "wait") {
                action.kind = ActionKind::Wait;
                action.duration = value.as<float>();
                if (action.duration < 0.0f)
                    fail(value, sourceName, "'wait' cannot be negative");
            } else if (key == "moveTo") {
                action.kind = ActionKind::MoveTo;
                if (!value.IsMap())
                    fail(value, sourceName, "Expected a map for 'moveTo'");
                if (!value["to"] || !value["duration"])
                    fail(value, sourceName, "'moveTo' needs 'to' and 'duration'");
                action.target = parseVector2F(value["to"], sourceName);
                action.duration = value["duration"].as<float>();
                if (action.duration <= 0.0f)
                    fail(value, sourceName, "'moveTo.duration' must be positive");
            } else if (key == "moveToPlayer") {
                action.kind = ActionKind::MoveToPlayer;
                if (!value.IsMap())
                    fail(value, sourceName, "Expected a map for 'moveToPlayer'");
                if (value["mode"]) {
                    const auto mode = value["mode"].as<std::string>();
                    if (mode == "linear") action.moveMode = MoveMode::Linear;
                    else if (mode == "homing") action.moveMode = MoveMode::Homing;
                    else fail(value["mode"], sourceName, "Unknown moveToPlayer mode '" + mode + "' (expected 'linear' or 'homing')");
                }
                if (action.moveMode == MoveMode::Linear) {
                    if (!value["duration"])
                        fail(value, sourceName, "Linear 'moveToPlayer' needs 'duration'");
                    action.duration = value["duration"].as<float>();
                    if (action.duration <= 0.0f)
                        fail(value["duration"], sourceName, "'moveToPlayer.duration' must be positive");
                    if (value["speed"])
                        fail(value["speed"], sourceName, "'moveToPlayer.speed' is only valid with 'mode: homing'");
                } else {
                    if (!value["speed"] || !value["timeout"])
                        fail(value, sourceName, "Homing 'moveToPlayer' needs 'speed' and 'timeout'");
                    action.speed = value["speed"].as<float>();
                    action.duration = value["timeout"].as<float>();
                    if (action.speed <= 0.0f)
                        fail(value["speed"], sourceName, "'moveToPlayer.speed' must be positive");
                    if (action.duration <= 0.0f)
                        fail(value["timeout"], sourceName, "'moveToPlayer.timeout' must be positive");
                    if (value["duration"])
                        fail(value["duration"], sourceName, "'moveToPlayer.duration' is only valid with 'mode: linear'");
                }
            } else if (key == "shoot") {
                action.kind = ActionKind::Shoot;
                action.shoot = parseShoot(value, sourceName);
            } else if (key == "despawn") {
                action.kind = ActionKind::Despawn;
            } else if (key == "emit") {
                action.kind = ActionKind::Emit;
                action.signal = value.as<std::string>();
            } else if (key == "waitSignal" || key == "dialogue") {
                action.kind = ActionKind::WaitSignal;
                action.signal = value.as<std::string>();
                if (key == "dialogue") action.signal += "_done";
            } else {
                fail(node, sourceName, "Unknown action: " + key);
            }

            return action;
        }

        auto parseActions(const YAML::Node& node, const std::string_view sourceName) -> std::vector<Action> {
            std::vector<Action> actions;
            if (!node) return actions;
            if (!node.IsSequence()) fail(node, sourceName, "Expected a sequence of actions");

            for (const auto& item : node)
                actions.push_back(parseAction(item, sourceName));

            return actions;
        }

        auto parseSpawn(const YAML::Node& node, const std::string_view sourceName) -> EnemySpawn {
            if (!node.IsMap()) fail(node, sourceName, "Expected a map for an enemy spawn");

            EnemySpawn spawn{};
            if (!node["type"]) fail(node, sourceName, "Enemy spawn needs 'type'");
            if (!node["position"]) fail(node, sourceName, "Enemy spawn needs 'position'");

            spawn.type = node["type"].as<std::string>();
            spawn.position = parseVector2F(node["position"], sourceName);
            if (node["id"]) spawn.id = node["id"].as<std::string>();
            if (node["persist"]) spawn.persist = node["persist"].as<bool>();
            spawn.actions = parseActions(node["actions"], sourceName);

            if (const auto delay = node["delay"] ? node["delay"].as<float>() : 0.0f; delay > 0.0f) {
                Action waitAction{};
                waitAction.kind = ActionKind::Wait;
                waitAction.duration = delay;
                spawn.actions.insert(spawn.actions.begin(), waitAction);
            } else if (delay < 0.0f) {
                fail(node["delay"], sourceName, "'delay' cannot be negative");
            }

            return spawn;
        }

        auto parseCondition(const YAML::Node& node, const std::string_view sourceName) -> Condition {
            if (!node.IsMap() || node.size() != 1)
                fail(node, sourceName, "Each condition must be a map with exactly one key");

            const auto& entry = node.begin();
            const auto key = entry->first.as<std::string>();
            const auto& value = entry->second;

            Condition condition{};
            if (key == "time") {
                condition.kind = ConditionKind::TimeElapsed;
                condition.time = value.as<float>();
                if (condition.time < 0.0f) fail(value, sourceName, "'time' cannot be negative");
            } else if (key == "enemiesCleared") {
                if (!value.as<bool>()) fail(value, sourceName, "'enemiesCleared' only supports true");
                condition.kind = ConditionKind::EnemiesCleared;
            } else if (key == "signal") {
                condition.kind = ConditionKind::SignalRaised;
                condition.signal = value.as<std::string>();
            } else if (key == "bossHpZero") {
                condition.kind = ConditionKind::BossHpZero;
                condition.target = value.as<std::string>();
            } else {
                fail(node, sourceName, "Unknown condition: " + key);
            }

            return condition;
        }

        auto parsePhase(const YAML::Node& node, const size_t phaseIndex, const std::string_view sourceName) -> Phase {
            if (!node.IsMap()) fail(node, sourceName, "Expected a map for a phase");

            Phase phase{};
            phase.id = node["id"] ? node["id"].as<std::string>() : std::format("phase_{}", phaseIndex + 1);
            if (node["worldPaused"]) phase.worldPaused = node["worldPaused"].as<bool>();

            if (const auto& cuesNode = node["cues"]) {
                if (!cuesNode.IsSequence()) fail(cuesNode, sourceName, "Expected a sequence for 'cues'");
                for (const auto& cueNode : cuesNode) {
                    if (!cueNode.IsMap()) fail(cueNode, sourceName, "Expected a map for a cue");

                    Cue cue{};
                    cue.at = cueNode["at"] ? cueNode["at"].as<float>() : 0.0f;
                    if (cue.at < 0.0f) fail(cueNode, sourceName, "'at' cannot be negative");
                    if (cueNode["target"]) cue.target = cueNode["target"].as<std::string>();

                    if (const auto& spawnsNode = cueNode["spawn"]) {
                        if (!spawnsNode.IsSequence()) fail(spawnsNode, sourceName, "Expected a sequence for 'spawn'");
                        for (const auto& spawnNode : spawnsNode)
                            cue.spawns.push_back(parseSpawn(spawnNode, sourceName));
                    }

                    cue.actions = parseActions(cueNode["actions"], sourceName);
                    if (!cue.spawns.empty() && !cue.actions.empty())
                        fail(cueNode, sourceName, "A cue cannot have both 'spawn' and 'actions'; attach actions to spawn entries or use target");
                    if (cue.target && cue.spawns.empty() && cue.actions.empty())
                        fail(cueNode, sourceName, "A cue with 'target' needs 'actions'");
                    if (!cue.target && cue.spawns.empty() && !cue.actions.empty())
                        fail(cueNode, sourceName, "A cue with 'actions' needs 'target'");

                    phase.cues.push_back(std::move(cue));
                }
            }

            if (const auto& untilNode = node["until"]) {
                if (!untilNode.IsSequence()) fail(untilNode, sourceName, "Expected a sequence for 'until'");
                for (const auto& conditionNode : untilNode)
                    phase.until.push_back(parseCondition(conditionNode, sourceName));
            }

            if (const auto& endNode = node["onEnd"]) {
                if (!endNode.IsMap()) fail(endNode, sourceName, "Expected a map for 'onEnd'");
                if (endNode["clearBullets"]) phase.onEnd.clearBullets = endNode["clearBullets"].as<bool>();
                if (endNode["clearEnemies"]) phase.onEnd.clearEnemies = endNode["clearEnemies"].as<bool>();
            }

            if (const auto& barNode = node["bossBar"]) {
                if (!barNode.IsMap() || !barNode["target"] || !barNode["hp"] || !barNode["time"])
                    fail(barNode, sourceName, "'bossBar' needs 'target', 'hp' and 'time'");
                phase.bossBar = BossBar{
                    .target = barNode["target"].as<std::string>(),
                    .hp = barNode["hp"].as<int>(),
                    .time = barNode["time"].as<float>(),
                };
                if (phase.bossBar->hp <= 0) fail(barNode, sourceName, "'bossBar.hp' must be positive");
            }

            return phase;
        }
    }

    auto parseLevelScript(const std::string_view source, const std::string_view sourceName) -> LevelScript {
        YAML::Node root;
        try {
            root = YAML::Load(std::string(source));
        } catch (const YAML::Exception& error) {
            throw LevelScriptError(std::format("{}: {}", sourceName, error.what()));
        }

        if (!root || !root.IsMap()) fail(root, sourceName, "Level script root must be a map");

        LevelScript script{};

        if (const auto& metaNode = root["meta"]) {
            if (!metaNode.IsMap()) fail(metaNode, sourceName, "Expected a map for 'meta'");
            if (metaNode["background"]) script.meta.background = textureFromName(metaNode["background"].as<std::string>());
            if (metaNode["music"]) script.meta.music = audioFromName(metaNode["music"].as<std::string>());
        }

        if (const auto& typesNode = root["types"]) {
            if (!typesNode.IsMap()) fail(typesNode, sourceName, "Expected a map for 'types'");
            for (const auto& entry : typesNode) {
                const auto name = entry.first.as<std::string>();
                const auto& defNode = entry.second;
                if (!defNode.IsMap() || !defNode["sprite"])
                    fail(defNode, sourceName, "Enemy type '" + name + "' needs 'sprite'");

                EnemyTypeDef def{};
                def.texture = textureFromName(defNode["sprite"].as<std::string>());
                if (defNode["hp"]) def.hp = defNode["hp"].as<int>();
                if (def.hp <= 0) fail(defNode, sourceName, "Enemy type '" + name + "' hp must be positive");
                script.types.emplace(name, def);
            }
        }

        if (const auto& phasesNode = root["phases"]) {
            if (!phasesNode.IsSequence() || phasesNode.size() == 0)
                fail(phasesNode, sourceName, "'phases' must be a non-empty sequence");

            for (size_t i = 0; i < phasesNode.size(); ++i) {
                auto phase = parsePhase(phasesNode[i], i, sourceName);
                std::ranges::stable_sort(phase.cues, [](const Cue& left, const Cue& right) {
                    return left.at < right.at;
                });
                script.phases.push_back(std::move(phase));
            }
        } else {
            fail(root, sourceName, "Level script needs 'phases'");
        }

        for (size_t i = 0; i + 1 < script.phases.size(); ++i) {
            if (script.phases[i].until.empty())
                fail(root, sourceName, std::format("Phase '{}' needs 'until' (only the last phase may omit it)", script.phases[i].id));
        }

        // Validate references after all spawns are known.
        std::unordered_map<std::string, size_t> declaredIds;
        for (size_t phaseIndex = 0; phaseIndex < script.phases.size(); ++phaseIndex) {
            for (const auto& phase = script.phases[phaseIndex]; const auto& cue : phase.cues) {
                for (const auto& spawn : cue.spawns) {
                    if (!script.types.contains(spawn.type))
                        fail(root, sourceName, "Unknown enemy type '" + spawn.type + "'");
                    if (spawn.id) {
                        if (!declaredIds.emplace(*spawn.id, phaseIndex).second)
                            fail(root, sourceName, "Enemy id '" + *spawn.id + "' is declared more than once");
                    }
                }
            }
        }

        for (const auto& phase : script.phases) {
            for (const auto& cue : phase.cues) {
                if (cue.target && !declaredIds.contains(*cue.target))
                    fail(root, sourceName, "Cue targets unknown enemy id '" + *cue.target + "'");
            }
            for (const auto& condition : phase.until) {
                if (condition.kind == ConditionKind::BossHpZero && !declaredIds.contains(condition.target))
                    fail(root, sourceName, "bossHpZero targets unknown enemy id '" + condition.target + "'");
            }
            if (phase.bossBar && !declaredIds.contains(phase.bossBar->target))
                fail(root, sourceName, "bossBar targets unknown enemy id '" + phase.bossBar->target + "'");
        }

        return script;
    }
}
