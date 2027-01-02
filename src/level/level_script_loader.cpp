#include "level_script_loader.h"

#include <format>
#include <fstream>
#include <sstream>

#include "level_script_parser.h"
#include "level_scripts.generated.h"

namespace rgp {
    namespace {
        auto readFile(const std::filesystem::path& path) -> std::string {
            std::ifstream file(path, std::ios::binary);
            if (!file.is_open()) throw LevelScriptError("Could not open level script: " + path.string());

            std::ostringstream stream;
            stream << file.rdbuf();
            return stream.str();
        }
    }

    auto levelScriptStem(const LevelId id) -> const char* {
        switch (id) {
            case LevelId::LevelOne: return "level1";
            default: return "level1";
        }
    }

    auto loadLevelScriptFile(const std::filesystem::path& path) -> LevelScript {
        return parseLevelScript(readFile(path), path.string());
    }

    auto levelScriptPath(const LevelId id) -> std::filesystem::path {
#ifdef NDEBUG
        return {};
#else
        const auto directory = std::filesystem::path(LEVEL_SCRIPT_DIR);
        return directory / (std::string(levelScriptStem(id)) + ".yml");
#endif
    }

    auto loadLevelScript(const LevelId id) -> LevelScript {
#ifndef NDEBUG
        const auto path = levelScriptPath(id);
        return loadLevelScriptFile(path);
#else
        for (const auto& level : generated_levels::EMBEDDED_LEVELS) {
            if (level.name == std::string_view(levelScriptStem(id)))
                return parseLevelScript(level.content, std::format("{} (embedded)", level.name));
        }
        throw LevelScriptError(std::format("Level '{}' is not embedded", levelScriptStem(id)));
#endif
    }
}
