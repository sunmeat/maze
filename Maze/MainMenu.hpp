#pragma once

#include "GameConfig.hpp"

#include <cstdint>
#include <iosfwd>
#include <optional>

namespace maze {

class MainMenu {
public:
    [[nodiscard]] std::optional<WorldSettings> configure(
        std::istream& input, std::ostream& output, std::uint32_t randomSeed) const;
};

} // namespace maze
