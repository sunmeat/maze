#pragma once

#include <cstddef>
#include <cstdint>
#include <random>
#include <stdexcept>
#include <utility>
#include <vector>

namespace maze {

[[nodiscard]] inline std::size_t randomIndex(std::mt19937& random, std::size_t bound) {
    if (bound == 0) {
        throw std::invalid_argument("Random selection requires a non-zero range");
    }

    constexpr std::uint64_t engineRange =
        static_cast<std::uint64_t>(std::mt19937::max()) -
        static_cast<std::uint64_t>(std::mt19937::min()) + 1;
    if (bound > engineRange) {
        throw std::invalid_argument("Random selection range exceeds the engine range");
    }
    const auto range = static_cast<std::uint64_t>(bound);
    const std::uint64_t limit = engineRange - engineRange % range;
    std::uint64_t value{};
    do {
        value = static_cast<std::uint64_t>(random()) - std::mt19937::min();
    } while (value >= limit);
    return static_cast<std::size_t>(value % range);
}

template <typename Value>
void deterministicShuffle(std::vector<Value>& values, std::mt19937& random) {
    for (std::size_t remaining = values.size(); remaining > 1; --remaining) {
        const auto selected = randomIndex(random, remaining);
        std::swap(values[remaining - 1], values[selected]);
    }
}

} // namespace maze
