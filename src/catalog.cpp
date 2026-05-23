#include "gmods/catalog.hpp"

#include "gmods/hash.hpp"
#include "gmods/version.hpp"
#include "io_helpers.hpp"

#include <sstream>

namespace gmods {
namespace {

InstallState parse_install_state(std::string_view text) {
    if (text == "not_installed") {
        return InstallState::NotInstalled;
    }
    if (text == "installed") {
        return InstallState::Installed;
    }
    if (text == "installing") {
        return InstallState::Installing;
    }
    if (text == "uninstalling") {
        return InstallState::Uninstalling;
    }
    return InstallState::Unknown;
}

FileEntry parse_file(gsexp::FormView form) {
    FileEntry file;
    file.path = string_arg(form, "path");
    file.size_bytes = uint_arg(form, "size", 0);
    file.hash = string_arg(form, "hash");
    return file;
}

std::vector<FileEntry> file_list(gsexp::FormView form) {
    std::vector<FileEntry> files;
    gsexp::Node list = form.find("files");
    if (!list.valid()) {
        return files;
    }
    bool first = true;
    for (gsexp::Node child : list.children()) {
        if (first) {
            first = false;
            continue;
        }
        if (child.is_list() && child.head().is_atom("file")) {
            files.push_back(parse_file(gsexp::FormView(child)));
        }
    }
    return files;
}

PackageManifest manifest_from_catalog_form(gsexp::FormView form, std::string_view source_name,
                                           std::vector<Diagnostic>* diagnostics) {
    PackageManifest manifest;
    manifest.manifest_source = std::string(source_name);
    manifest.location.source_name = std::string(source_name);
    manifest.id = string_arg(form, "id");
    manifest.title = string_arg(form, "title");
    manifest.author = string_arg(form, "author");
    manifest.version = string_arg(form, "version");
    manifest.summary = string_arg(form, "summary");
    manifest.description = string_arg(form, "description");
    manifest.game_version = string_arg(form, "game_version");
    manifest.content_root = string_arg(form, "content_root");
    manifest.apis = string_list(form, "apis");
    manifest.tags = string_list(form, "tags");
    manifest.required = bool_arg(form, "required", false);
    manifest.enabled_by_default = bool_arg(form, "enabled_by_default", true);
    for (const std::string& text : string_list(form, "dependencies")) {
        std::optional<Dependency> dependency = parse_dependency(text);
        if (dependency) {
            manifest.dependencies.push_back(*dependency);
        } else {
            diagnostics->push_back(
                make_error("invalid-dependency", text, std::string(source_name)));
        }
    }
    for (const std::string& text : string_list(form, "optional_dependencies")) {
        std::optional<Dependency> dependency = parse_dependency(text);
        if (dependency) {
            manifest.optional_dependencies.push_back(*dependency);
        }
    }
    for (const std::string& text : string_list(form, "conflicts")) {
        std::optional<Dependency> dependency = parse_dependency(text);
        if (dependency) {
            manifest.conflicts.push_back(*dependency);
        }
    }
    manifest.package_id = hash_text(manifest.id);
    return manifest;
}

} // namespace

bool LoadCatalogResult::ok() const {
    for (const Diagnostic& diagnostic : diagnostics) {
        if (diagnostic.severity == DiagnosticSeverity::Error) {
            return false;
        }
    }
    return true;
}

LoadCatalogResult load_catalog_string(std::string_view text, std::string source_name) {
    LoadCatalogResult loaded;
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
        !parsed.root(0).head().is_atom("catalog")) {
        loaded.diagnostics.push_back(
            make_error("invalid-root", "catalog root must be (catalog ...)", source_name));
        return loaded;
    }

    bool first = true;
    for (gsexp::Node child : parsed.root(0).children()) {
        if (first) {
            first = false;
            continue;
        }
        if (!child.is_list() || !child.head().is_atom("package")) {
            continue;
        }
        gsexp::FormView form(child);
        CatalogEntry entry;
        entry.manifest = manifest_from_catalog_form(form, source_name, &loaded.diagnostics);
        entry.download_url = string_arg(form, "download_url");
        entry.content_hash = string_arg(form, "content_hash");
        entry.signature = string_arg(form, "signature");
        entry.changelog = string_arg(form, "changelog");
        entry.license = string_arg(form, "license");
        entry.screenshots = string_list(form, "screenshots");
        entry.files = file_list(form);
        entry.total_bytes = uint_arg(form, "total_bytes", 0);
        entry.install_state = parse_install_state(string_arg(form, "install_state"));
        entry.status_text = string_arg(form, "status");
        loaded.entries.push_back(std::move(entry));
    }
    return loaded;
}

LoadCatalogResult load_catalog_file(const std::filesystem::path& path) {
    std::error_code error;
    std::optional<std::string> text = read_text_file(path, &error);
    if (!text) {
        LoadCatalogResult loaded;
        loaded.diagnostics.push_back(
            make_error("read-failed", "could not read catalog: " + error.message(), path.string()));
        return loaded;
    }
    return load_catalog_string(*text, path.string());
}

std::string save_catalog_string(const std::vector<CatalogEntry>& entries) {
    std::ostringstream output;
    output << "(catalog\n";
    for (const CatalogEntry& entry : entries) {
        const PackageManifest& manifest = entry.manifest;
        output << "  (package\n";
        output << string_form("id", manifest.id, 4);
        output << string_form("title", manifest.title, 4);
        output << string_form("author", manifest.author, 4);
        output << string_form("version", manifest.version, 4);
        output << string_form("summary", manifest.summary, 4);
        output << string_form("description", manifest.description, 4);
        output << string_form("game_version", manifest.game_version, 4);
        output << string_form("content_root", manifest.content_root, 4);
        output << string_form("download_url", entry.download_url, 4);
        output << string_form("content_hash", entry.content_hash, 4);
        output << string_form("signature", entry.signature, 4);
        output << string_form("changelog", entry.changelog, 4);
        output << string_form("license", entry.license, 4);
        output << uint_form("total_bytes", entry.total_bytes, 4);
        output << string_form("install_state", install_state_name(entry.install_state), 4);
        output << string_form("status", entry.status_text, 4);
        output << list_form("apis", manifest.apis, 4);
        output << list_form("tags", manifest.tags, 4);
        output << list_form("screenshots", entry.screenshots, 4);
        if (!entry.files.empty()) {
            output << "    (files\n";
            for (const FileEntry& file : entry.files) {
                output << "      (file\n";
                output << string_form("path", file.path, 8);
                output << uint_form("size", file.size_bytes, 8);
                output << string_form("hash", file.hash, 8);
                output << "      )\n";
            }
            output << "    )\n";
        }
        output << "  )\n";
    }
    output << ")\n";
    return output.str();
}

bool save_catalog_file(const std::filesystem::path& path, const std::vector<CatalogEntry>& entries,
                       std::error_code* error) {
    return write_text_file(path, save_catalog_string(entries), error);
}

} // namespace gmods
