#include "gmods/hash.hpp"

namespace gmods {

std::uint64_t hash_text(std::string_view text) {
    std::uint64_t hash = 14695981039346656037ull;
    for (const char ch : text) {
        hash ^= static_cast<unsigned char>(ch);
        hash *= 1099511628211ull;
    }
    if (hash == 0) {
        return 1;
    }
    return hash;
}

} // namespace gmods
