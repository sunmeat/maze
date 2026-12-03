#pragma once

#include "Position.hpp"

#include <algorithm>
#include <chrono>
#include <cstdint>
#include <stdexcept>

namespace maze {

enum class GenerationAlgorithm {
    RecursiveBacktracking,
    RandomizedPrim,
    RandomizedKruskal,
    Wilson,
    CellularAutomata
};

enum class Difficulty {
    Easy,
    Normal,
    Hard
};

[[nodiscard]] constexpr int difficultyIndex(Difficulty difficulty) noexcept {
    return static_cast<int>(difficulty);
}

[[nodiscard]] constexpr const char* algorithmName(GenerationAlgorithm algorithm) noexcept {
    switch (algorithm) {
    case GenerationAlgorithm::RecursiveBacktracking: return "Recursive Backtracking";
    case GenerationAlgorithm::RandomizedPrim: return "Randomized Prim";
    case GenerationAlgorithm::RandomizedKruskal: return "Randomized Kruskal";
    case GenerationAlgorithm::Wilson: return "Wilson's Algorithm";
    case GenerationAlgorithm::CellularAutomata: return "Cellular Automata";
    }
    return "Unknown";
}

[[nodiscard]] constexpr const char* difficultyName(Difficulty difficulty) noexcept {
    switch (difficulty) {
    case Difficulty::Easy: return "Easy";
    case Difficulty::Normal: return "Normal";
    case Difficulty::Hard: return "Hard";
    }
    return "Unknown";
}

struct WorldSettings {
    int width{40};
    int height{10};
    GenerationAlgorithm algorithm{GenerationAlgorithm::RecursiveBacktracking};
    Difficulty difficulty{Difficulty::Normal};
    std::uint32_t seed{1};
};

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
    GenerationAlgorithm algorithm{GenerationAlgorithm::RecursiveBacktracking};
    Difficulty difficulty{Difficulty::Normal};
    std::uint32_t seed{1};
    int level{1};
};

[[nodiscard]] inline GameConfig makeLevelConfig(const WorldSettings& settings, int level) {
    if (level < 1 || settings.width < 3 || settings.height < 3 ||
        settings.width > 101 || settings.height > 61) {
        throw std::invalid_argument("World dimensions and level must be in range");
    }
    const int levelOffset = std::min(level - 1, 100000);
    const auto difficulty = static_cast<Difficulty>(
        std::min(2, difficultyIndex(settings.difficulty) + levelOffset));
    const int width = std::min(101, settings.width + levelOffset * 2);
    const int height = std::min(61, settings.height + levelOffset * 2);
    GameConfig config;
    config.width = width;
    config.height = height;
    config.start = {0, 2};
    config.exit = {width - 1, height - 3};
    config.initialHealth = 100;
    config.enemyDamage = 20 + difficultyIndex(difficulty) * 5;
    config.algorithm = settings.algorithm;
    config.difficulty = difficulty;
    config.seed = settings.seed + static_cast<std::uint32_t>(levelOffset) * 0x9e3779b9U;
    config.level = level;
    return config;
}

} // namespace maze
