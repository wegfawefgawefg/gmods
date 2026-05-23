#include "gmods/resolve.hpp"

#include "gmods/hash.hpp"
#include "gmods/version.hpp"

#include <algorithm>
#include <unordered_map>
#include <unordered_set>

namespace gmods {
namespace {

Diagnostic make_error(std::string code, std::string message, SourceLocation location,
                      std::string related_id = {}) {
    Diagnostic diagnostic;
    diagnostic.severity = DiagnosticSeverity::Error;
    diagnostic.code = std::move(code);
    diagnostic.message = std::move(message);
    diagnostic.location = std::move(location);
    diagnostic.related_id = std::move(related_id);
    return diagnostic;
}

bool contains_id(const std::vector<std::string>& ids, std::string_view id) {
    return std::find(ids.begin(), ids.end(), id) != ids.end();
}

bool package_enabled(const PackageManifest& manifest, const Selection& selection) {
    if (manifest.required) {
        return true;
    }
    if (contains_id(selection.disabled, manifest.id)) {
        return false;
    }
    if (!selection.enabled.empty()) {
        return contains_id(selection.enabled, manifest.id);
    }
    return manifest.enabled_by_default;
}

bool version_ok(const PackageManifest& package, const Dependency& dependency) {
    if (dependency.constraint.op == VersionOp::Any) {
        return true;
    }
    std::optional<Version> version = parse_version(package.version);
    if (!version) {
        return false;
    }
    return satisfies_constraint(*version, dependency.constraint);
}

} // namespace

ResolveResult resolve_packages(std::span<const PackageManifest> available,
                               const Selection& selection) {
    ResolveResult result;
    std::unordered_map<std::string, const PackageManifest*> by_id;
    std::vector<const PackageManifest*> enabled;

    for (const PackageManifest& package : available) {
        if (package.id.empty()) {
            result.diagnostics.push_back(
                make_error("missing-id", "package has no id", package.location));
            continue;
        }
        if (by_id.find(package.id) != by_id.end()) {
            result.diagnostics.push_back(make_error("duplicate-package",
                                                    "duplicate package id: " + package.id,
                                                    package.location, package.id));
            continue;
        }
        by_id.emplace(package.id, &package);
    }

    for (const PackageManifest& package : available) {
        if (package_enabled(package, selection)) {
            enabled.push_back(&package);
        }
    }

    for (const std::string& disabled : selection.disabled) {
        auto found = by_id.find(disabled);
        if (found != by_id.end() && found->second->required) {
            result.diagnostics.push_back(
                make_error("disabled-required", "required package cannot be disabled: " + disabled,
                           found->second->location, disabled));
        }
    }

    std::unordered_set<std::string> enabled_ids;
    for (const PackageManifest* package : enabled) {
        enabled_ids.insert(package->id);
    }

    for (const PackageManifest* package : enabled) {
        for (const Dependency& dependency : package->dependencies) {
            auto found = by_id.find(dependency.id);
            if (found == by_id.end()) {
                result.diagnostics.push_back(make_error("missing-dependency",
                                                        "missing dependency: " + dependency.id,
                                                        package->location, package->id));
                continue;
            }
            if (enabled_ids.find(dependency.id) == enabled_ids.end()) {
                result.diagnostics.push_back(make_error("disabled-dependency",
                                                        "dependency is disabled: " + dependency.id,
                                                        package->location, package->id));
                continue;
            }
            if (!version_ok(*found->second, dependency)) {
                result.diagnostics.push_back(make_error("version-mismatch",
                                                        "dependency version does not satisfy: " +
                                                            format_dependency(dependency),
                                                        package->location, package->id));
            }
        }
        for (const Dependency& conflict : package->conflicts) {
            auto found = by_id.find(conflict.id);
            if (found == by_id.end() || enabled_ids.find(conflict.id) == enabled_ids.end()) {
                continue;
            }
            if (version_ok(*found->second, conflict)) {
                result.diagnostics.push_back(make_error("conflict",
                                                        "package conflicts with: " + conflict.id,
                                                        package->location, package->id));
            }
        }
    }

    std::unordered_map<std::string, int> depth_cache;
    std::unordered_set<std::string> visiting;
    auto depth_of = [&](auto&& self, const PackageManifest& package) -> int {
        auto cached = depth_cache.find(package.id);
        if (cached != depth_cache.end()) {
            return cached->second;
        }
        if (!visiting.insert(package.id).second) {
            result.diagnostics.push_back(make_error("dependency-cycle",
                                                    "dependency cycle includes: " + package.id,
                                                    package.location, package.id));
            return 0;
        }

        int depth = 0;
        for (const Dependency& dependency : package.dependencies) {
            auto found = by_id.find(dependency.id);
            if (found != by_id.end() && enabled_ids.find(dependency.id) != enabled_ids.end()) {
                depth = std::max(depth, self(self, *found->second) + 1);
            }
        }

        visiting.erase(package.id);
        depth_cache[package.id] = depth;
        return depth;
    };

    std::sort(enabled.begin(), enabled.end(),
              [&](const PackageManifest* left, const PackageManifest* right) {
                  const int left_depth = depth_of(depth_of, *left);
                  const int right_depth = depth_of(depth_of, *right);
                  if (left_depth != right_depth) {
                      return left_depth < right_depth;
                  }
                  return left->id < right->id;
              });

    result.ordered.reserve(enabled.size());
    result.content_roots.reserve(enabled.size());
    for (const PackageManifest* package : enabled) {
        result.ordered.push_back(*package);
        result.content_roots.push_back(
            ContentRoot{package->package_id, package->id, package->content_root});
    }

    return result;
}

} // namespace gmods
