#include "gmods/manifest.hpp"

#include "gmods/hash.hpp"
#include "gmods/version.hpp"
#include "io_helpers.hpp"

#include <sstream>
#include <unordered_set>

namespace gmods {
namespace {

bool known_field(std::string_view field) {
    return field == "id" || field == "title" || field == "author" || field == "version" ||
           field == "summary" || field == "description" || field == "game_version" ||
           field == "content_root" || field == "dependencies" || field == "optional_dependencies" ||
           field == "conflicts" || field == "apis" || field == "scripts" || field == "tags" ||
           field == "required" || field == "enabled_by_default";
}

std::vector<Dependency> dependency_list(gsexp::FormView form, std::string_view field,
                                        std::vector<Diagnostic>* diagnostics,
                                        std::string_view source_name) {
    std::vector<Dependency> dependencies;
    for (const std::string& text : string_list(form, field)) {
        std::optional<Dependency> dependency = parse_dependency(text);
        if (dependency) {
            dependencies.push_back(*dependency);
        } else {
            diagnostics->push_back(make_error("invalid-dependency",
                                              "invalid dependency expression: " + text,
                                              std::string(source_name)));
        }
    }
    return dependencies;
}

std::vector<ScriptFile> script_list(gsexp::FormView form, std::vector<Diagnostic>* diagnostics,
                                    std::string_view source_name) {
    std::vector<ScriptFile> scripts;
    gsexp::Node list = form.find("scripts");
    if (!list.valid()) {
        return scripts;
    }

    bool first = true;
    for (gsexp::Node child : list.children()) {
        if (first) {
            first = false;
            continue;
        }
        if (!child.is_list()) {
            diagnostics->push_back(make_error("invalid-script", "script entries must be forms",
                                              std::string(source_name)));
            continue;
        }
        gsexp::FormView script_form(child);
        ScriptFile script;
        std::string stage_text = string_arg(script_form, "stage");
        if (stage_text.empty() || !parse_stage(stage_text, &script.stage)) {
            diagnostics->push_back(
                make_error("invalid-stage", "script has invalid stage", std::string(source_name)));
            continue;
        }
        script.path = string_arg(script_form, "path");
        if (script.path.empty()) {
            diagnostics->push_back(make_error("missing-script-path", "script is missing path",
                                              std::string(source_name)));
            continue;
        }
        scripts.push_back(std::move(script));
    }
    return scripts;
}

void validate_unknown_fields(gsexp::FormView form, std::string_view source_name,
                             std::vector<Diagnostic>* diagnostics) {
    bool first = true;
    for (gsexp::Node child : form.node().children()) {
        if (first) {
            first = false;
            continue;
        }
        if (!child.is_list() || !child.head().valid()) {
            diagnostics->push_back(make_error("invalid-field", "manifest fields must be forms",
                                              std::string(source_name)));
            continue;
        }
        const std::string_view field = child.head().text();
        if (!known_field(field)) {
            diagnostics->push_back(make_error("unknown-field",
                                              "unknown manifest field: " + std::string(field),
                                              std::string(source_name)));
        }
    }
}

void validate_manifest(PackageManifest* manifest, std::vector<Diagnostic>* diagnostics) {
    if (manifest->id.empty()) {
        diagnostics->push_back(
            make_error("missing-id", "package manifest is missing id", manifest->manifest_source));
    }
    if (manifest->title.empty()) {
        manifest->title = manifest->id;
    }
    if (manifest->version.empty()) {
        diagnostics->push_back(make_error("missing-version", "package manifest is missing version",
                                          manifest->manifest_source, manifest->id));
    } else if (!parse_version(manifest->version)) {
        diagnostics->push_back(make_error("invalid-version", "package version is invalid",
                                          manifest->manifest_source, manifest->id));
    }
    if (manifest->content_root.empty()) {
        manifest->content_root = ".";
    }

    std::unordered_set<std::string> seen;
    for (const Dependency& dep : manifest->dependencies) {
        if (!seen.insert(dep.id).second) {
            diagnostics->push_back(make_error("duplicate-dependency",
                                              "duplicate dependency: " + dep.id,
                                              manifest->manifest_source, manifest->id));
        }
    }
}

} // namespace

bool LoadManifestResult::ok() const {
    for (const Diagnostic& diagnostic : diagnostics) {
        if (diagnostic.severity == DiagnosticSeverity::Error) {
            return false;
        }
    }
    return true;
}

LoadManifestResult load_manifest_string(std::string_view text, std::string source_name,
                                        std::string package_root) {
    LoadManifestResult loaded;
    loaded.manifest.manifest_source = source_name;
    loaded.manifest.content_root = std::move(package_root);
    loaded.manifest.location.source_name = source_name;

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
        !parsed.root(0).head().is_atom("package")) {
        loaded.diagnostics.push_back(
            make_error("invalid-root", "manifest root must be (package ...)", source_name));
        return loaded;
    }

    gsexp::FormView form(parsed.root(0));
    validate_unknown_fields(form, source_name, &loaded.diagnostics);

    loaded.manifest.id = string_arg(form, "id");
    loaded.manifest.title = string_arg(form, "title");
    loaded.manifest.author = string_arg(form, "author");
    loaded.manifest.version = string_arg(form, "version");
    loaded.manifest.summary = string_arg(form, "summary");
    loaded.manifest.description = string_arg(form, "description");
    loaded.manifest.game_version = string_arg(form, "game_version");
    std::string content_root = string_arg(form, "content_root");
    if (!content_root.empty()) {
        loaded.manifest.content_root = std::move(content_root);
    }
    loaded.manifest.dependencies =
        dependency_list(form, "dependencies", &loaded.diagnostics, source_name);
    loaded.manifest.optional_dependencies =
        dependency_list(form, "optional_dependencies", &loaded.diagnostics, source_name);
    loaded.manifest.conflicts =
        dependency_list(form, "conflicts", &loaded.diagnostics, source_name);
    loaded.manifest.apis = string_list(form, "apis");
    loaded.manifest.tags = string_list(form, "tags");
    loaded.manifest.required = bool_arg(form, "required", false);
    loaded.manifest.enabled_by_default = bool_arg(form, "enabled_by_default", true);
    loaded.manifest.scripts = script_list(form, &loaded.diagnostics, source_name);
    loaded.manifest.package_id = hash_text(loaded.manifest.id);

    validate_manifest(&loaded.manifest, &loaded.diagnostics);
    return loaded;
}

LoadManifestResult load_manifest_file(const std::filesystem::path& path, std::string package_root) {
    std::error_code error;
    std::optional<std::string> text = read_text_file(path, &error);
    if (!text) {
        LoadManifestResult loaded;
        loaded.manifest.manifest_source = path.string();
        loaded.manifest.content_root = std::move(package_root);
        loaded.diagnostics.push_back(make_error(
            "read-failed", "could not read manifest: " + error.message(), path.string()));
        return loaded;
    }
    return load_manifest_string(*text, path.string(), std::move(package_root));
}

std::string save_manifest_string(const PackageManifest& manifest) {
    std::ostringstream output;
    output << "(package\n";
    output << string_form("id", manifest.id);
    output << string_form("title", manifest.title);
    output << string_form("author", manifest.author);
    output << string_form("version", manifest.version);
    output << string_form("summary", manifest.summary);
    output << string_form("description", manifest.description);
    output << string_form("game_version", manifest.game_version);
    output << string_form("content_root", manifest.content_root);
    output << bool_form("required", manifest.required);
    output << bool_form("enabled_by_default", manifest.enabled_by_default);
    std::vector<std::string> deps;
    for (const Dependency& dependency : manifest.dependencies) {
        deps.push_back(format_dependency(dependency));
    }
    output << list_form("dependencies", deps);
    deps.clear();
    for (const Dependency& dependency : manifest.optional_dependencies) {
        deps.push_back(format_dependency(dependency));
    }
    output << list_form("optional_dependencies", deps);
    deps.clear();
    for (const Dependency& dependency : manifest.conflicts) {
        deps.push_back(format_dependency(dependency));
    }
    output << list_form("conflicts", deps);
    output << list_form("apis", manifest.apis);
    output << list_form("tags", manifest.tags);
    if (!manifest.scripts.empty()) {
        output << "    (scripts\n";
        for (const ScriptFile& script : manifest.scripts) {
            output << "      (script\n";
            output << string_form("stage", stage_name(script.stage), 8);
            output << string_form("path", script.path, 8);
            output << "      )\n";
        }
        output << "    )\n";
    }
    output << ")\n";
    return output.str();
}

bool save_manifest_file(const std::filesystem::path& path, const PackageManifest& manifest,
                        std::error_code* error) {
    return write_text_file(path, save_manifest_string(manifest), error);
}

} // namespace gmods
