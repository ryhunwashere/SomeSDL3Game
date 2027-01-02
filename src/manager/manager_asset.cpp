#include "manager_asset.h"

#include <utility>

#include <SDL3/SDL_log.h>

#include "../except_sdl.h"
#include "../util/util_logger.h"

rgp::AssetManager::LoadedArchive::~LoadedArchive() {
    if (archive)
        util::logging::log("Asset bin unloaded: %s", path.c_str());
}

rgp::AssetManager::AssetManager(std::filesystem::path binDirectory)
    : m_binDirectory(std::move(binDirectory)) {}

auto rgp::AssetManager::getStream(const std::string_view binName, const std::string_view entryPath) -> Stream {
    auto archive = acquireArchive(binName);

    const auto bytes = archive->archive->get(entryPath);
    if (!bytes) [[unlikely]]
        throw SDLException("Asset entry not found: " + std::string(entryPath) + " in " + std::string(binName));

    auto* stream = SDL_IOFromConstMem(bytes->data(), bytes->size());
    if (!stream)
        throw SDLException("Asset stream creation error");

    return {std::move(archive), IOStreamHandle(stream)};
}

auto rgp::AssetManager::acquireArchive(const std::string_view binName) -> std::shared_ptr<LoadedArchive> {
    if (binName.empty())
        throw SDLException("Asset bin name is empty");

    if (const auto entry = m_archives.find(binName); entry != m_archives.end()) {
        if (auto existing = entry->second.lock()) {
            util::logging::log("Using already loaded asset bin: %s", existing->path.c_str());
            return existing;
        }
        m_archives.erase(entry);
    }

    const auto path = m_binDirectory / std::filesystem::path(binName);
    const auto pathString = path.string();

    util::logging::log("Loading asset bin: %s", pathString.c_str());

    const auto fileStream = IOStreamHandle(SDL_IOFromFile(pathString.c_str(), "rb"));
    if (!fileStream)
        throw SDLException("Asset bin open error: " + pathString);

    const auto rawSize = SDL_GetIOSize(fileStream.get());
    if (rawSize <= 0)
        throw SDLException("Asset bin size error: " + pathString);

    const auto fileSize = static_cast<size_t>(rawSize);
    if (static_cast<Sint64>(fileSize) != rawSize)
        throw SDLException("Asset bin too large: " + pathString);

    // Allocate the archive first and parse in place so Archive's spans stay valid.
    auto archive = std::make_shared<LoadedArchive>();
    archive->path = pathString;
    archive->data.resize(fileSize);

    size_t readOffset = 0;
    while (readOffset < fileSize) {
        const auto bytesRead = SDL_ReadIO(fileStream.get(), archive->data.data() + readOffset, fileSize - readOffset);
        if (bytesRead == 0)
            throw SDLException("Asset bin read error: " + pathString);
        readOffset += bytesRead;
    }

    auto parsed = binarchive::Archive::parse(archive->data);
    if (!parsed)
        throw SDLException("Asset bin parse error: " + parsed.error());

    archive->archive.emplace(std::move(*parsed));
    util::logging::log("Asset bin loaded: %s (%zu bytes, %zu entries)",
            pathString.c_str(), fileSize, archive->archive->entries().size());
    m_archives.emplace(std::string(binName), archive);
    return archive;
}
