#pragma once

#include "gmods/types.hpp"

#include <filesystem>
#include <string>
#include <string_view>

namespace gmods {

struct LoadManifestResult {
    PackageManifest manifest;
    std::vector<Diagnostic> diagnostics;

    bool ok() const;
};

LoadManifestResult load_manifest_string(std::string_view text, std::string source_name,
                                        std::string package_root);
LoadManifestResult load_manifest_file(const std::filesystem::path& path, std::string package_root);

std::string save_manifest_string(const PackageManifest& manifest);
bool save_manifest_file(const std::filesystem::path& path, const PackageManifest& manifest,
                        std::error_code* error = nullptr);

} // namespace gmods
