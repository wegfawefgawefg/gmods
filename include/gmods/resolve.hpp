#pragma once

#include "gmods/types.hpp"

#include <span>

namespace gmods {

ResolveResult resolve_packages(std::span<const PackageManifest> available,
                               const Selection& selection);

} // namespace gmods
