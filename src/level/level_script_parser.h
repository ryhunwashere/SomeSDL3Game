#pragma once

#include <string_view>

#include "level_script.h"

namespace rgp {
    auto parseLevelScript(std::string_view source, std::string_view sourceName) -> LevelScript;
}
