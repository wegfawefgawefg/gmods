#pragma once

#include "gmods/types.hpp"

#include <filesystem>
#include <string>
#include <string_view>

namespace gmods {

struct LoadCatalogResult {
    std::vector<CatalogEntry> entries;
    std::vector<Diagnostic> diagnostics;

    bool ok() const;
};

LoadCatalogResult load_catalog_string(std::string_view text, std::string source_name);
LoadCatalogResult load_catalog_file(const std::filesystem::path& path);
std::string save_catalog_string(const std::vector<CatalogEntry>& entries);
bool save_catalog_file(const std::filesystem::path& path, const std::vector<CatalogEntry>& entries,
                       std::error_code* error = nullptr);

} // namespace gmods
