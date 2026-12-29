#include "asset_pak.h"

#include <cstdint>
#include <cstring>
#include <ranges>
#include <string>
#include <utility>

#include "../except_sdl.h"
#include "pak_format.h"

namespace {
    auto readU32(const std::byte* bytes) -> uint32_t {
        uint32_t value = 0;
        for (size_t i = 0; i < sizeof(value); ++i)
            value |= static_cast<uint32_t>(static_cast<uint8_t>(bytes[i])) << (8 * i);
        return value;
    }

    auto readU64(const std::byte* bytes) -> uint64_t {
        uint64_t value = 0;
        for (size_t i = 0; i < sizeof(value); ++i)
            value |= static_cast<uint64_t>(static_cast<uint8_t>(bytes[i])) << (8 * i);
        return value;
    }
}

rgp::PakFile::PakFile(const std::string_view pakPath) {
    const auto path = std::string{pakPath};

    const auto fileStream = IOStreamHandle(SDL_IOFromFile(path.c_str(), "rb"));
    if (!fileStream)
        throw SDLException("Pak file open error");

    const auto rawSize = SDL_GetIOSize(fileStream.get());
    if (rawSize < static_cast<Sint64>(pak::HEADER_SIZE))
        throw SDLException("Pak file size error");

    const auto fileSize = static_cast<size_t>(rawSize);
    if (static_cast<Sint64>(fileSize) != rawSize)
        throw SDLException("Pak file too large");

    // Single allocation; the stream handle closes on any failure below.
    m_data.resize(fileSize);

    size_t readOffset = 0;
    while (readOffset < fileSize) {
        const auto bytesRead = SDL_ReadIO(fileStream.get(), m_data.data() + readOffset, fileSize - readOffset);
        if (bytesRead == 0)
            throw SDLException("Pak file read error");
        readOffset += bytesRead;
    }

    if (std::memcmp(m_data.data(), pak::MAGIC, sizeof(pak::MAGIC)) != 0)
        throw SDLException("Pak file magic error");

    if (const auto version = readU32(m_data.data() + 4); version != pak::VERSION)
        throw SDLException("Pak file version mismatch");

    const auto entryCount = readU32(m_data.data() + 8);

    if (constexpr size_t MIN_ENTRY_SIZE = sizeof(uint32_t) + 2 * sizeof(uint64_t);
        entryCount > (m_data.size() - pak::HEADER_SIZE) / MIN_ENTRY_SIZE)
        throw SDLException("Pak file invalid entry count");

    m_index.reserve(entryCount);

    size_t cursor = pak::HEADER_SIZE;
    for (uint32_t i = 0; i < entryCount; ++i) {
        if (m_data.size() - cursor < sizeof(uint32_t))
            throw SDLException("Pak file truncated in entry table");

        const auto nameLength = readU32(m_data.data() + cursor);
        cursor += sizeof(uint32_t);

        if (nameLength > m_data.size() - cursor || m_data.size() - cursor - nameLength < 2 * sizeof(uint64_t))
            throw SDLException("Pak file truncated in entry table");

        auto name = std::string(reinterpret_cast<const char*>(m_data.data() + cursor), nameLength);
        cursor += nameLength;

        const auto dataOffset = readU64(m_data.data() + cursor);
        cursor += sizeof(uint64_t);

        const auto dataSize = readU64(m_data.data() + cursor);
        cursor += sizeof(uint64_t);

        if (dataOffset > m_data.size() || dataSize > m_data.size() - dataOffset)
            throw SDLException("Pak entry data out of bounds");

        if (!m_index.emplace(std::move(name), Entry{
                .dataOffset = static_cast<size_t>(dataOffset),
                .dataSize = static_cast<size_t>(dataSize)
            }).second)
            throw SDLException("Pak entry name collision");
    }

    // Entries must point past the entry table; cursor is now the data section start.
    for (const auto& [dataOffset, dataSize] : m_index | std::views::values) {
        if (dataOffset < cursor)
            throw SDLException("Pak entry overlaps entry table");
    }

    SDL_Log("Pak file loaded: %s (%zu bytes, %zu entries)", path.c_str(), fileSize, m_index.size());
}

rgp::PakFile::~PakFile() {
    SDL_Log("Pak file destroyed");
}

auto rgp::PakFile::open(const std::string_view name) -> IOStreamHandle {
    const auto entry = m_index.find(name);
    if (entry == m_index.end())
        throw SDLException("Pak entry not found");

    auto* stream = SDL_IOFromConstMem(m_data.data() + entry->second.dataOffset, entry->second.dataSize);
    if (!stream)
        throw SDLException("Pak entry stream creation error");

    return IOStreamHandle(stream);
}
