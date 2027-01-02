#include "asset_manifest.h"

#include "asset_manifest.generated.h"

#include <iterator>
#include <string>

#include "integrity.h"

#include "../except_sdl.h"

auto rgp::verifyAssetBins(const std::filesystem::path& binDirectory) -> void {
    auto manifest = binarchive::Manifest{};
    manifest.entries.reserve(std::size(generated_manifest::ENTRIES));
    for (const auto& entry : generated_manifest::ENTRIES) {
        manifest.entries.push_back({
            .binName = entry.name,
            .size = entry.size,
            .sha256 = entry.sha256,
        });
    }

    if (!binarchive::verifyManifestSignature(manifest, generated_manifest::SIGNATURE, generated_manifest::PUBLIC_KEY))
        throw SDLException("Asset manifest signature verification failed");

    if (const auto result = binarchive::verifyBins(binDirectory, manifest); !result) [[unlikely]]
        throw SDLException("Asset verification failed: " + result.error());
}
