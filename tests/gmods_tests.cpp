#include "gmods/gmods.hpp"

#include <cstdlib>
#include <iostream>

namespace {

int failures = 0;

void check(bool condition, const char* message) {
    if (condition) {
        return;
    }
    std::cerr << "FAIL: " << message << "\n";
    ++failures;
}

bool has_error(const std::vector<gmods::Diagnostic>& diagnostics, std::string_view code) {
    for (const gmods::Diagnostic& diagnostic : diagnostics) {
        if (diagnostic.severity == gmods::DiagnosticSeverity::Error && diagnostic.code == code) {
            return true;
        }
    }
    return false;
}

gmods::PackageManifest manifest_from_text(const char* text) {
    gmods::LoadManifestResult loaded = gmods::load_manifest_string(text, "package.lisp", ".");
    check(loaded.ok(), "manifest should load");
    return loaded.manifest;
}

void test_version_constraints() {
    std::optional<gmods::Dependency> dep = gmods::parse_dependency("base >=1.2.0");
    std::optional<gmods::Version> version = gmods::parse_version("1.3.0");
    check(dep.has_value(), "dependency should parse");
    check(version.has_value(), "version should parse");
    check(dep && version && gmods::satisfies_constraint(*version, dep->constraint),
          "version should satisfy dependency");
}

void test_manifest_load() {
    gmods::LoadManifestResult loaded = gmods::load_manifest_string(R"(
(package
  (id "base")
  (title "Base")
  (author "vega")
  (version "1.0.0")
  (summary "Base package")
  (description "Base package for tests")
  (game_version "0.1.0")
  (content_root "base")
  (required true)
  (dependencies)
  (optional_dependencies "extras >=1.0.0")
  (conflicts "badmod")
  (apis "items" "sprites")
  (scripts
    (script (stage "settings") (path "settings.lua"))
    (script (stage "content") (path "content.lua"))
    (script (stage "runtime") (path "runtime.lua")))
  (tags "core"))
)",
                                                                   "base/package.lisp", "base");

    check(loaded.ok(), "valid manifest should load");
    check(loaded.manifest.id == "base", "id should parse");
    check(loaded.manifest.required, "required should parse");
    check(loaded.manifest.scripts.size() == 3, "scripts should parse");
    check(loaded.manifest.optional_dependencies.size() == 1, "optional deps should parse");
    check(loaded.manifest.conflicts.size() == 1, "conflicts should parse");
}

void test_manifest_errors() {
    gmods::LoadManifestResult loaded = gmods::load_manifest_string(R"(
(package
  (id "bad")
  (version "not.a.version")
  (unknown "x"))
)",
                                                                   "bad/package.lisp", "bad");
    check(!loaded.ok(), "bad manifest should fail");
    check(has_error(loaded.diagnostics, "unknown-field"), "unknown field should fail");
    check(has_error(loaded.diagnostics, "invalid-version"), "invalid version should fail");
}

void test_selection_round_trip() {
    gmods::Selection selection;
    selection.enabled = {"base", "expansion"};
    selection.disabled = {"debug"};
    std::string saved = gmods::save_selection_string(selection);
    gmods::LoadSelectionResult loaded = gmods::load_selection_string(saved, "selection.lisp");
    check(loaded.ok(), "selection should reload");
    check(loaded.selection.enabled.size() == 2, "enabled should round trip");
    check(loaded.selection.disabled.size() == 1, "disabled should round trip");
}

void test_resolve_order() {
    gmods::PackageManifest base = manifest_from_text(R"(
(package (id "base") (version "1.0.0") (required true) (content_root "base"))
)");
    gmods::PackageManifest expansion = manifest_from_text(R"(
(package
  (id "expansion")
  (version "1.0.0")
  (content_root "expansion")
  (dependencies "base >=1.0.0"))
)");

    gmods::Selection selection;
    selection.enabled = {"base", "expansion"};
    std::vector<gmods::PackageManifest> packages = {base, expansion};
    gmods::ResolveResult resolved = gmods::resolve_packages(packages, selection);
    check(resolved.ok(), "packages should resolve");
    check(resolved.ordered.size() == 2, "two packages should be active");
    check(resolved.ordered[0].id == "base", "base should sort before dependent");
    check(resolved.content_roots[1].path == "expansion", "content roots should be emitted");
}

void test_resolve_errors() {
    gmods::PackageManifest mod = manifest_from_text(R"(
(package
  (id "mod")
  (version "1.0.0")
  (dependencies "missing >=1.0.0"))
)");
    gmods::Selection selection;
    selection.enabled = {"mod"};
    std::vector<gmods::PackageManifest> packages = {mod};
    gmods::ResolveResult resolved = gmods::resolve_packages(packages, selection);
    check(!resolved.ok(), "missing dep should fail");
    check(has_error(resolved.diagnostics, "missing-dependency"), "missing dep should report");
}

void test_conflict() {
    gmods::PackageManifest left = manifest_from_text(R"(
(package (id "left") (version "1.0.0") (conflicts "right"))
)");
    gmods::PackageManifest right = manifest_from_text(R"(
(package (id "right") (version "1.0.0"))
)");
    gmods::Selection selection;
    selection.enabled = {"left", "right"};
    std::vector<gmods::PackageManifest> packages = {left, right};
    gmods::ResolveResult resolved = gmods::resolve_packages(packages, selection);
    check(!resolved.ok(), "conflict should fail");
    check(has_error(resolved.diagnostics, "conflict"), "conflict should report");
}

void test_catalog_round_trip() {
    gmods::CatalogEntry entry;
    entry.manifest.id = "base";
    entry.manifest.title = "Base";
    entry.manifest.version = "1.0.0";
    entry.manifest.author = "vega";
    entry.download_url = "https://example.invalid/base.zip";
    entry.content_hash = "abc";
    entry.signature = "sig";
    entry.total_bytes = 12;
    entry.files.push_back(gmods::FileEntry{"package.lisp", 12, "hash"});
    entry.install_state = gmods::InstallState::Installed;

    std::string saved = gmods::save_catalog_string({entry});
    gmods::LoadCatalogResult loaded = gmods::load_catalog_string(saved, "catalog.lisp");
    check(loaded.ok(), "catalog should reload");
    check(loaded.entries.size() == 1, "catalog should contain one entry");
    check(loaded.entries[0].files.size() == 1, "catalog files should round trip");
}

} // namespace

int main() {
    test_version_constraints();
    test_manifest_load();
    test_manifest_errors();
    test_selection_round_trip();
    test_resolve_order();
    test_resolve_errors();
    test_conflict();
    test_catalog_round_trip();

    if (failures != 0) {
        std::cerr << failures << " test failure(s)\n";
        return EXIT_FAILURE;
    }

    std::cout << "gmods tests passed\n";
    return EXIT_SUCCESS;
}
