#pragma once

#include "gmods/types.hpp"

#include <optional>
#include <string>
#include <string_view>

namespace gmods {

std::optional<Version> parse_version(std::string_view text);
std::optional<VersionConstraint> parse_version_constraint(std::string_view text);
std::optional<Dependency> parse_dependency(std::string_view text);

int compare_versions(const Version& left, const Version& right);
bool satisfies_constraint(const Version& version, const VersionConstraint& constraint);
std::string format_version(const Version& version);
std::string format_constraint(const VersionConstraint& constraint);
std::string format_dependency(const Dependency& dependency);

} // namespace gmods
