#pragma once
#include "cofamily.hpp"
#include <limits>
#include <stdexcept>

namespace cad5 {
constexpr Cost limit = std::numeric_limits<Cost>::max();
// Use the symmetric range [-limit, limit] so reverse costs are representable.
inline Cost checked(Cost x) {
    if (x < -limit) throw std::overflow_error("unrepresentable reverse cost");
    return x;
}
inline Cost add(Cost a, Cost b) {
    checked(a);
    checked(b);
    if ((b > 0 && a > limit - b) || (b < 0 && a < -limit - b))
        throw std::overflow_error("cost addition overflow");
    return a + b;
}
inline Cost scale_by(Cost factor, Cost x) {
    checked(x);
    if (factor < 0 || (factor && (x > limit / factor || x < -limit / factor)))
        throw std::overflow_error("cost scaling overflow");
    return factor * x;
}
inline Cost count_cost(std::size_t n) {
    if (n > static_cast<std::uintmax_t>(limit)) throw std::overflow_error("count overflow");
    return static_cast<Cost>(n);
}
}
