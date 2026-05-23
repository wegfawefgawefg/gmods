#include "gmods/types.hpp"

namespace gmods {

bool ResolveResult::ok() const {
    for (const Diagnostic& diagnostic : diagnostics) {
        if (diagnostic.severity == DiagnosticSeverity::Error) {
            return false;
        }
    }
    return true;
}

std::string_view severity_name(DiagnosticSeverity severity) {
    switch (severity) {
    case DiagnosticSeverity::Info:
        return "info";
    case DiagnosticSeverity::Warning:
        return "warning";
    case DiagnosticSeverity::Error:
        return "error";
    }
    return "error";
}

std::string_view stage_name(Stage stage) {
    switch (stage) {
    case Stage::Settings:
        return "settings";
    case Stage::Content:
        return "content";
    case Stage::Runtime:
        return "runtime";
    }
    return "content";
}

bool parse_stage(std::string_view text, Stage* stage) {
    if (text == "settings") {
        *stage = Stage::Settings;
        return true;
    }
    if (text == "content") {
        *stage = Stage::Content;
        return true;
    }
    if (text == "runtime") {
        *stage = Stage::Runtime;
        return true;
    }
    return false;
}

std::string_view install_state_name(InstallState state) {
    switch (state) {
    case InstallState::Unknown:
        return "unknown";
    case InstallState::NotInstalled:
        return "not_installed";
    case InstallState::Installed:
        return "installed";
    case InstallState::Installing:
        return "installing";
    case InstallState::Uninstalling:
        return "uninstalling";
    }
    return "unknown";
}

} // namespace gmods
