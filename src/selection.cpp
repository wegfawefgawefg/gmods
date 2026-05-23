#include "gmods/selection.hpp"

#include "io_helpers.hpp"

#include <sstream>

namespace gmods {

bool LoadSelectionResult::ok() const {
    for (const Diagnostic& diagnostic : diagnostics) {
        if (diagnostic.severity == DiagnosticSeverity::Error) {
            return false;
        }
    }
    return true;
}

LoadSelectionResult load_selection_string(std::string_view text, std::string source_name) {
    LoadSelectionResult loaded;
    gsexp::ParseResult parsed = gsexp::parse(text);
    if (!parsed.ok) {
        for (const gsexp::Diagnostic& source_diagnostic : parsed.diagnostics) {
            Diagnostic diagnostic;
            diagnostic.severity = DiagnosticSeverity::Error;
            diagnostic.code = "parse-error";
            diagnostic.message = source_diagnostic.message;
            diagnostic.location.source_name = source_name;
            diagnostic.location.line = source_diagnostic.line;
            diagnostic.location.column = source_diagnostic.column;
            loaded.diagnostics.push_back(std::move(diagnostic));
        }
        return loaded;
    }

    if (parsed.root_count() != 1 || !parsed.root(0).is_list() ||
        !parsed.root(0).head().is_atom("mods_selection")) {
        loaded.diagnostics.push_back(
            make_error("invalid-root", "selection root must be (mods_selection ...)", source_name));
        return loaded;
    }

    gsexp::FormView form(parsed.root(0));
    loaded.selection.enabled = string_list(form, "enabled");
    loaded.selection.disabled = string_list(form, "disabled");
    return loaded;
}

LoadSelectionResult load_selection_file(const std::filesystem::path& path) {
    std::error_code error;
    std::optional<std::string> text = read_text_file(path, &error);
    if (!text) {
        LoadSelectionResult loaded;
        loaded.diagnostics.push_back(make_error(
            "read-failed", "could not read selection: " + error.message(), path.string()));
        return loaded;
    }
    return load_selection_string(*text, path.string());
}

std::string save_selection_string(const Selection& selection) {
    std::ostringstream output;
    output << "(mods_selection\n";
    output << list_form("enabled", selection.enabled);
    output << list_form("disabled", selection.disabled);
    output << ")\n";
    return output.str();
}

bool save_selection_file(const std::filesystem::path& path, const Selection& selection,
                         std::error_code* error) {
    return write_text_file(path, save_selection_string(selection), error);
}

} // namespace gmods
