#pragma once

#include "gmods/types.hpp"

#include <filesystem>
#include <string>
#include <string_view>

namespace gmods {

struct LoadSelectionResult {
    Selection selection;
    std::vector<Diagnostic> diagnostics;

    bool ok() const;
};

LoadSelectionResult load_selection_string(std::string_view text, std::string source_name);
LoadSelectionResult load_selection_file(const std::filesystem::path& path);
std::string save_selection_string(const Selection& selection);
bool save_selection_file(const std::filesystem::path& path, const Selection& selection,
                         std::error_code* error = nullptr);

} // namespace gmods
