#pragma once
#include <cstddef>
#include <filesystem>
#include <memory>
#include <optional>
#include <string>
#include <string_view>
#include <unordered_map>
#include <vector>

#include "archive_reader.h"

#include "../asset/asset_stream.h"

namespace rgp {
    class AssetManager {
        struct LoadedArchive {
            ~LoadedArchive();

            std::string path;
            std::vector<std::byte> data;
            std::optional<binarchive::Archive> archive;
        };

    public:
        class Stream {
        public:
            Stream() = default;
            ~Stream() = default;

            Stream(const Stream&) = delete;
            auto operator=(const Stream&) -> Stream& = delete;
            Stream(Stream&&) noexcept = default;
            auto operator=(Stream&&) noexcept -> Stream& = default;

            [[nodiscard]] auto get() const noexcept -> SDL_IOStream* { return m_stream.get(); }
            explicit operator SDL_IOStream*() const noexcept         { return m_stream.get(); }
            [[nodiscard]] explicit operator bool() const noexcept    { return static_cast<bool>(m_stream); }

        private:
            friend class AssetManager;

            Stream(std::shared_ptr<LoadedArchive> archive, IOStreamHandle stream)
                : m_archive(std::move(archive)), m_stream(std::move(stream)) {}

            // m_stream must be destroyed before m_archive
            std::shared_ptr<LoadedArchive> m_archive;
            IOStreamHandle                 m_stream;
        };

        explicit AssetManager(std::filesystem::path binDirectory = ".");
        [[nodiscard]] auto getStream(std::string_view binName, std::string_view entryPath) -> Stream;

    private:
        struct StringHash {
            using is_transparent = void;
            auto operator()(const std::string_view name) const noexcept -> size_t {
                return std::hash<std::string_view>{}(name);
            }
        };

        struct StringEqual {
            using is_transparent = void;
            auto operator()(const std::string_view leftHash, const std::string_view rightHash) const noexcept -> bool {
                return leftHash == rightHash;
            }
        };

        [[nodiscard]] auto acquireArchive(std::string_view binName) -> std::shared_ptr<LoadedArchive>;

        std::filesystem::path m_binDirectory;
        std::unordered_map<std::string, std::weak_ptr<LoadedArchive>, StringHash, StringEqual> m_archives;
    };
} // namespace rgp
