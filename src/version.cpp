#include "gmods/version.hpp"

#include <charconv>
#include <sstream>

namespace gmods {
namespace {

std::optional<int> parse_part(std::string_view text) {
    if (text.empty()) {
        return std::nullopt;
    }
    int value = 0;
    const char* begin = text.data();
    const char* end = begin + text.size();
    auto result = std::from_chars(begin, end, value);
    if (result.ec != std::errc{} || result.ptr != end || value < 0) {
        return std::nullopt;
    }
    return value;
}

std::string_view trim(std::string_view text) {
    while (!text.empty() && (text.front() == ' ' || text.front() == '\t')) {
        text.remove_prefix(1);
    }
    while (!text.empty() && (text.back() == ' ' || text.back() == '\t')) {
        text.remove_suffix(1);
    }
    return text;
}

VersionOp parse_op(std::string_view* text) {
    if (text->starts_with(">=")) {
        text->remove_prefix(2);
        return VersionOp::GreaterEqual;
    }
    if (text->starts_with("<=")) {
        text->remove_prefix(2);
        return VersionOp::LessEqual;
    }
    if (text->starts_with("!=")) {
        text->remove_prefix(2);
        return VersionOp::NotEqual;
    }
    if (text->starts_with("=")) {
        text->remove_prefix(1);
        return VersionOp::Equal;
    }
    if (text->starts_with(">")) {
        text->remove_prefix(1);
        return VersionOp::Greater;
    }
    if (text->starts_with("<")) {
        text->remove_prefix(1);
        return VersionOp::Less;
    }
    return VersionOp::Any;
}

std::string op_text(VersionOp op) {
    switch (op) {
    case VersionOp::Any:
        return "";
    case VersionOp::Equal:
        return "=";
    case VersionOp::NotEqual:
        return "!=";
    case VersionOp::Greater:
        return ">";
    case VersionOp::GreaterEqual:
        return ">=";
    case VersionOp::Less:
        return "<";
    case VersionOp::LessEqual:
        return "<=";
    }
    return "";
}

} // namespace

std::optional<Version> parse_version(std::string_view text) {
    text = trim(text);
    Version version;

    const std::size_t suffix_pos = text.find_first_of("-+");
    if (suffix_pos != std::string_view::npos) {
        version.suffix = std::string(text.substr(suffix_pos));
        text = text.substr(0, suffix_pos);
    }

    std::string_view parts[3]{};
    int part_count = 0;
    while (part_count < 3) {
        const std::size_t dot = text.find('.');
        parts[part_count++] = text.substr(0, dot);
        if (dot == std::string_view::npos) {
            break;
        }
        text.remove_prefix(dot + 1);
    }

    if (part_count < 1 || part_count > 3 || text.find('.') != std::string_view::npos) {
        return std::nullopt;
    }

    std::optional<int> major = parse_part(parts[0]);
    if (!major) {
        return std::nullopt;
    }
    version.major = *major;

    if (part_count > 1) {
        std::optional<int> minor = parse_part(parts[1]);
        if (!minor) {
            return std::nullopt;
        }
        version.minor = *minor;
    }
    if (part_count > 2) {
        std::optional<int> patch = parse_part(parts[2]);
        if (!patch) {
            return std::nullopt;
        }
        version.patch = *patch;
    }

    return version;
}

std::optional<VersionConstraint> parse_version_constraint(std::string_view text) {
    text = trim(text);
    VersionConstraint constraint;
    constraint.op = parse_op(&text);
    text = trim(text);
    if (text.empty()) {
        constraint.op = VersionOp::Any;
        return constraint;
    }
    std::optional<Version> version = parse_version(text);
    if (!version) {
        return std::nullopt;
    }
    constraint.version = *version;
    if (constraint.op == VersionOp::Any) {
        constraint.op = VersionOp::GreaterEqual;
    }
    return constraint;
}

std::optional<Dependency> parse_dependency(std::string_view text) {
    text = trim(text);
    const std::size_t space = text.find_first_of(" \t");
    Dependency dependency;
    if (space == std::string_view::npos) {
        dependency.id = std::string(text);
        dependency.constraint.op = VersionOp::Any;
        return dependency.id.empty() ? std::nullopt : std::optional<Dependency>(dependency);
    }

    dependency.id = std::string(text.substr(0, space));
    std::optional<VersionConstraint> constraint = parse_version_constraint(text.substr(space + 1));
    if (dependency.id.empty() || !constraint) {
        return std::nullopt;
    }
    dependency.constraint = *constraint;
    return dependency;
}

int compare_versions(const Version& left, const Version& right) {
    if (left.major != right.major) {
        return left.major < right.major ? -1 : 1;
    }
    if (left.minor != right.minor) {
        return left.minor < right.minor ? -1 : 1;
    }
    if (left.patch != right.patch) {
        return left.patch < right.patch ? -1 : 1;
    }
    return left.suffix.compare(right.suffix);
}

bool satisfies_constraint(const Version& version, const VersionConstraint& constraint) {
    const int compared = compare_versions(version, constraint.version);
    switch (constraint.op) {
    case VersionOp::Any:
        return true;
    case VersionOp::Equal:
        return compared == 0;
    case VersionOp::NotEqual:
        return compared != 0;
    case VersionOp::Greater:
        return compared > 0;
    case VersionOp::GreaterEqual:
        return compared >= 0;
    case VersionOp::Less:
        return compared < 0;
    case VersionOp::LessEqual:
        return compared <= 0;
    }
    return false;
}

std::string format_version(const Version& version) {
    std::ostringstream output;
    output << version.major << "." << version.minor << "." << version.patch << version.suffix;
    return output.str();
}

std::string format_constraint(const VersionConstraint& constraint) {
    if (constraint.op == VersionOp::Any) {
        return {};
    }
    return op_text(constraint.op) + format_version(constraint.version);
}

std::string format_dependency(const Dependency& dependency) {
    std::string constraint = format_constraint(dependency.constraint);
    if (constraint.empty()) {
        return dependency.id;
    }
    return dependency.id + " " + constraint;
}

} // namespace gmods
