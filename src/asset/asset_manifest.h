#pragma once

#include <filesystem>

namespace rgp {
    auto verifyAssetBins(const std::filesystem::path& binDirectory = ".") -> void;
}
