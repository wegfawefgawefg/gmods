#pragma once

#include "gmods/types.hpp"
#include "gsexp/sexp.hpp"

#include <filesystem>
#include <fstream>
#include <iterator>
#include <optional>
#include <sstream>
#include <string>
#include <string_view>

namespace gmods {

inline void clear_error(std::error_code* error) {
    if (error != nullptr) {
        error->clear();
    }
}

inline void set_error(std::error_code* output, std::error_code value) {
    if (output != nullptr) {
        *output = value;
    }
}

inline std::optional<std::string> read_text_file(const std::filesystem::path& path,
                                                 std::error_code* error = nullptr) {
    std::ifstream file(path, std::ios::binary);
    if (!file) {
        set_error(error, std::make_error_code(std::errc::no_such_file_or_directory));
        return std::nullopt;
    }
    std::string text((std::istreambuf_iterator<char>(file)), std::istreambuf_iterator<char>());
    clear_error(error);
    return text;
}

inline bool write_text_file(const std::filesystem::path& path, std::string_view text,
                            std::error_code* error = nullptr) {
    std::ofstream file(path, std::ios::binary);
    if (!file) {
        set_error(error, std::make_error_code(std::errc::permission_denied));
        return false;
    }
    file.write(text.data(), static_cast<std::streamsize>(text.size()));
    if (!file) {
        set_error(error, std::make_error_code(std::errc::io_error));
        return false;
    }
    clear_error(error);
    return true;
}

inline Diagnostic make_diagnostic(DiagnosticSeverity severity, std::string code,
                                  std::string message, std::string source_name,
                                  std::string related_id = {}) {
    Diagnostic diagnostic;
    diagnostic.severity = severity;
    diagnostic.code = std::move(code);
    diagnostic.message = std::move(message);
    diagnostic.location.source_name = std::move(source_name);
    diagnostic.related_id = std::move(related_id);
    return diagnostic;
}

inline Diagnostic make_error(std::string code, std::string message, std::string source_name,
                             std::string related_id = {}) {
    return make_diagnostic(DiagnosticSeverity::Error, std::move(code), std::move(message),
                           std::move(source_name), std::move(related_id));
}

inline std::string string_arg(gsexp::FormView form, std::string_view field) {
    std::optional<std::string> value = form.get_string(field);
    return value ? *value : std::string();
}

inline bool bool_arg(gsexp::FormView form, std::string_view field, bool fallback) {
    gsexp::Node value = form.find_arg(field, 0);
    if (!value.valid()) {
        return fallback;
    }
    if (value.is_atom("true")) {
        return true;
    }
    if (value.is_atom("false")) {
        return false;
    }
    return fallback;
}

inline std::uint64_t uint_arg(gsexp::FormView form, std::string_view field,
                              std::uint64_t fallback) {
    std::optional<std::string_view> value = form.get_string_view(field);
    if (!value) {
        return fallback;
    }
    std::uint64_t parsed = 0;
    for (char ch : *value) {
        if (ch < '0' || ch > '9') {
            return fallback;
        }
        parsed = parsed * 10u + static_cast<std::uint64_t>(ch - '0');
    }
    return parsed;
}

inline std::vector<std::string> string_list(gsexp::FormView form, std::string_view field) {
    std::vector<std::string> values;
    gsexp::Node list = form.find(field);
    if (!list.valid()) {
        return values;
    }
    bool first = true;
    for (gsexp::Node child : list.children()) {
        if (first) {
            first = false;
            continue;
        }
        if (child.is_string() || child.type() == gsexp::ValueType::Atom) {
            values.emplace_back(child.text());
        }
    }
    return values;
}

inline std::string string_form(std::string_view name, std::string_view value, int indent = 4) {
    std::ostringstream output;
    output << std::string(static_cast<std::size_t>(indent), ' ') << "(" << name << " "
           << gsexp::quote_string(value) << ")\n";
    return output.str();
}

inline std::string bool_form(std::string_view name, bool value, int indent = 4) {
    std::ostringstream output;
    output << std::string(static_cast<std::size_t>(indent), ' ') << "(" << name << " "
           << (value ? "true" : "false") << ")\n";
    return output.str();
}

inline std::string uint_form(std::string_view name, std::uint64_t value, int indent = 4) {
    std::ostringstream output;
    output << std::string(static_cast<std::size_t>(indent), ' ') << "(" << name << " " << value
           << ")\n";
    return output.str();
}

inline std::string list_form(std::string_view name, const std::vector<std::string>& values,
                             int indent = 4) {
    if (values.empty()) {
        return {};
    }
    std::ostringstream output;
    output << std::string(static_cast<std::size_t>(indent), ' ') << "(" << name;
    for (const std::string& value : values) {
        output << " " << gsexp::quote_string(value);
    }
    output << ")\n";
    return output.str();
}

} // namespace gmods
