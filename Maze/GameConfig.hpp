#pragma once

#include "Position.hpp"

#include <chrono>

namespace maze {

struct GameConfig {
    static constexpr int defaultWidth = 40;
    static constexpr int defaultHeight = 10;

    int width{defaultWidth};
    int height{defaultHeight};
    Position start{0, 2};
    Position exit{defaultWidth - 1, defaultHeight - 3};
    int initialHealth{100};
    int enemyDamage{20};
    std::chrono::milliseconds enemyMoveInterval{15};
};

} // namespace maze
