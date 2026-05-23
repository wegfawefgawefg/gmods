#include "gmods/gmods.hpp"

#include <iostream>

namespace {

void print_diagnostics(const std::vector<gmods::Diagnostic>& diagnostics) {
    for (const gmods::Diagnostic& diagnostic : diagnostics) {
        std::cout << gmods::severity_name(diagnostic.severity) << ": " << diagnostic.code << ": "
                  << diagnostic.message;
        if (!diagnostic.related_id.empty()) {
            std::cout << " [" << diagnostic.related_id << "]";
        }
        std::cout << "\n";
    }
}

} // namespace

int main() {
    gmods::LoadManifestResult base = gmods::load_manifest_string(R"(
(package
  (id "base")
  (title "Base")
  (author "vega")
  (version "1.0.0")
  (summary "Required base package")
  (content_root "mods/base")
  (required true)
  (apis "assets" "items")
  (scripts
    (script (stage "settings") (path "settings.lua"))
    (script (stage "content") (path "content.lua"))))
)",
                                                                 "base/package.lisp", "mods/base");

    gmods::LoadManifestResult hats = gmods::load_manifest_string(R"(
(package
  (id "hats")
  (title "Hat Pack")
  (author "vega")
  (version "1.1.0")
  (summary "Example content mod")
  (content_root "mods/hats")
  (dependencies "base >=1.0.0")
  (optional_dependencies "debug_tools")
  (scripts
    (script (stage "content") (path "hats.lua"))))
)",
                                                                 "hats/package.lisp", "mods/hats");

    print_diagnostics(base.diagnostics);
    print_diagnostics(hats.diagnostics);
    if (!base.ok() || !hats.ok()) {
        return 1;
    }

    gmods::Selection selection;
    selection.enabled = {"base", "hats"};

    std::vector<gmods::PackageManifest> packages = {base.manifest, hats.manifest};
    gmods::ResolveResult resolved = gmods::resolve_packages(packages, selection);
    print_diagnostics(resolved.diagnostics);

    std::cout << "load order:\n";
    for (const gmods::PackageManifest& package : resolved.ordered) {
        std::cout << "  " << package.id << " " << package.version << "\n";
    }

    std::cout << "content roots for gassets:\n";
    for (const gmods::ContentRoot& root : resolved.content_roots) {
        std::cout << "  " << root.package_id_text << " -> " << root.path << "\n";
    }

    return resolved.ok() ? 0 : 1;
}
