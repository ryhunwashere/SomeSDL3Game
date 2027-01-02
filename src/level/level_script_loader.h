#pragma once

#include <filesystem>

#include "level_script.h"

namespace rgp {
    auto levelScriptStem(LevelId id) -> const char*;
    auto levelScriptPath(LevelId id) -> std::filesystem::path;
    auto loadLevelScript(LevelId id) -> LevelScript;
    auto loadLevelScriptFile(const std::filesystem::path& path) -> LevelScript;
}
