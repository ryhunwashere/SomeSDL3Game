#pragma once
#include <cstddef>
#include <functional>
#include <string>
#include <string_view>
#include <unordered_map>
#include <vector>

#include "asset_stream.h"

namespace rgp {
    class PakFile {
    public:
        explicit PakFile(std::string_view pakPath);
        ~PakFile();

        PakFile(const PakFile&) = delete;
        auto operator=(const PakFile&) -> PakFile& = delete;
        PakFile(PakFile&&) = delete;
        auto operator=(PakFile&&) -> PakFile& = delete;

        [[nodiscard]] auto open(std::string_view name) -> IOStreamHandle;

    private:
        struct Entry {
            size_t dataOffset;
            size_t dataSize;
        };

        struct StringHash {
            using is_transparent = void;
            auto operator()(std::string_view name) const noexcept -> size_t {
                return std::hash<std::string_view>{}(name);
            }
        };

        struct StringEqual {
            using is_transparent = void;
            auto operator()(std::string_view lhs, std::string_view rhs) const noexcept -> bool {
                return lhs == rhs;
            }
        };

        std::vector<std::byte> m_data;
        std::unordered_map<std::string, Entry, StringHash, StringEqual> m_index;
    };
}
