#pragma once

#include <cstdint>
#include <string>
#include <string_view>
#include <vector>

namespace gmods {

using PackageId = std::uint64_t;

constexpr PackageId invalid_package_id = 0;

enum class DiagnosticSeverity : std::uint8_t {
    Info,
    Warning,
    Error,
};

enum class Stage : std::uint8_t {
    Settings,
    Content,
    Runtime,
};

enum class InstallState : std::uint8_t {
    Unknown,
    NotInstalled,
    Installed,
    Installing,
    Uninstalling,
};

struct SourceLocation {
    std::string source_name;
    int line = 0;
    int column = 0;
};

struct Diagnostic {
    DiagnosticSeverity severity = DiagnosticSeverity::Error;
    std::string code;
    std::string message;
    SourceLocation location;
    std::string related_id;
};

struct Version {
    int major = 0;
    int minor = 0;
    int patch = 0;
    std::string suffix;
};

enum class VersionOp : std::uint8_t {
    Any,
    Equal,
    NotEqual,
    Greater,
    GreaterEqual,
    Less,
    LessEqual,
};

struct VersionConstraint {
    VersionOp op = VersionOp::Any;
    Version version;
};

struct Dependency {
    std::string id;
    VersionConstraint constraint;
};

struct ScriptFile {
    Stage stage = Stage::Content;
    std::string path;
};

struct FileEntry {
    std::string path;
    std::uint64_t size_bytes = 0;
    std::string hash;
};

struct PackageManifest {
    PackageId package_id = invalid_package_id;
    std::string id;
    std::string title;
    std::string author;
    std::string version;
    std::string summary;
    std::string description;
    std::string game_version;
    std::string content_root;
    std::string manifest_source;
    std::vector<Dependency> dependencies;
    std::vector<Dependency> optional_dependencies;
    std::vector<Dependency> conflicts;
    std::vector<std::string> apis;
    std::vector<ScriptFile> scripts;
    std::vector<std::string> tags;
    bool required = false;
    bool enabled_by_default = true;
    SourceLocation location;
};

struct ContentRoot {
    PackageId package_id = invalid_package_id;
    std::string package_id_text;
    std::string path;
};

struct CatalogEntry {
    PackageManifest manifest;
    std::string download_url;
    std::string content_hash;
    std::string signature;
    std::string changelog;
    std::string license;
    std::vector<std::string> screenshots;
    std::vector<FileEntry> files;
    std::uint64_t total_bytes = 0;
    InstallState install_state = InstallState::Unknown;
    std::string status_text;
};

struct Selection {
    std::vector<std::string> enabled;
    std::vector<std::string> disabled;
};

struct ResolveResult {
    std::vector<PackageManifest> ordered;
    std::vector<ContentRoot> content_roots;
    std::vector<Diagnostic> diagnostics;

    bool ok() const;
};

std::string_view severity_name(DiagnosticSeverity severity);
std::string_view stage_name(Stage stage);
bool parse_stage(std::string_view text, Stage* stage);
std::string_view install_state_name(InstallState state);

} // namespace gmods
