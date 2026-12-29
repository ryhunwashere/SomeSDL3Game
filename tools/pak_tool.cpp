// Usage: pak_tool <asset directory> <output .pak>

#include <algorithm>
#include <cstdint>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <string>
#include <vector>

#include "../src/asset/pak_format.h"

namespace pak = rgp::pak;

namespace {
    struct PackedFile {
        std::string name;
        std::vector<std::byte> data;
    };

    auto readFile(const std::filesystem::path& path) -> std::vector<std::byte> {
        auto input = std::ifstream(path, std::ios::binary);
        if (!input)
            throw std::runtime_error("Failed to open " + path.string());

        input.seekg(0, std::ios::end);
        const auto fileSize = input.tellg();
        input.seekg(0, std::ios::beg);

        auto data = std::vector<std::byte>(fileSize);
        input.read(reinterpret_cast<char*>(data.data()), fileSize);
        if (!input)
            throw std::runtime_error("Failed to read " + path.string());

        return data;
    }

    void writeU32(std::ofstream& output, const uint32_t value) {
        char bytes[4];
        for (size_t i = 0; i < sizeof(bytes); ++i)
            bytes[i] = static_cast<char>((value >> (8 * i)) & 0xFF);
        output.write(bytes, sizeof(bytes));
    }

    void writeU64(std::ofstream& out, const uint64_t value) {
        char bytes[8];
        for (size_t i = 0; i < sizeof(bytes); ++i)
            bytes[i] = static_cast<char>((value >> (8 * i)) & 0xFF);
        out.write(bytes, sizeof(bytes));
    }
}

int main(const int argc, char* argv[]) {
    if (argc != 3) {
        std::cerr << "Usage: pak_tool <asset directory> <output .pak>\n";
        return EXIT_FAILURE;
    }

    const auto assetDir= argv[1];
    const auto outputFileName = argv[2];

    try {
        std::vector<PackedFile> files;

        for (const auto& entry : std::filesystem::recursive_directory_iterator(assetDir)) {
            if (!entry.is_regular_file())
                continue;

            files.push_back({
                .name = std::filesystem::relative(entry.path(), assetDir).generic_string(),
                .data = readFile(entry.path())
            });
        }

        if (files.empty()) {
            std::cerr << "No files found in " << assetDir << "\n";
            return EXIT_FAILURE;
        }

        std::ranges::sort(files,[](const PackedFile& a, const PackedFile& b) { return a.name < b.name; });

        size_t tableSize = 0;
        for (const auto& [name, data] : files)
            tableSize += sizeof(uint32_t) + name.size() + 2 * sizeof(uint64_t);

        const size_t dataStart = pak::HEADER_SIZE + tableSize;

        auto output = std::ofstream(outputFileName, std::ios::binary);
        if (!output) {
            std::cerr << "Failed to open " << outputFileName << "\n";
            return EXIT_FAILURE;
        }

        output.write(pak::MAGIC, sizeof(pak::MAGIC));
        writeU32(output, pak::VERSION);
        writeU32(output, static_cast<uint32_t>(files.size()));

        size_t offset = dataStart;
        for (const auto& [name, data] : files) {
            const auto nameSize = static_cast<uint32_t>(name.size());
            writeU32(output, nameSize);
            output.write(name.data(),  nameSize);

            writeU64(output, offset);
            writeU64(output, data.size());
            offset += data.size();
        }

        for (const auto& [name, data] : files)
            output.write(reinterpret_cast<const char*>(data.data()), static_cast<uint32_t>(data.size()));

        if (!output) {
            std::cerr << "Failed to write " << outputFileName << "\n";
            return EXIT_FAILURE;
        }

        std::cout << "Packed " << files.size() << " files (" << offset << " bytes) into " << outputFileName << "\n";
        return EXIT_SUCCESS;

    } catch (const std::exception& err) {
        std::cerr << "pak_tool: " << err.what() << "\n";
        return EXIT_FAILURE;
    }
}
