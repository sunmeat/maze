#pragma once

#include "GameConfig.hpp"

#include <random>
#include <vector>

namespace maze {

enum class CellType {
    Floor,
    Wall,
    Border,
    Coin
};

class Maze {
public:
    Maze(const GameConfig& config, std::mt19937& random);

    [[nodiscard]] bool contains(Position position) const noexcept;
    [[nodiscard]] bool isWalkable(Position position) const noexcept;
    [[nodiscard]] CellType cellAt(Position position) const noexcept;
    [[nodiscard]] bool collectCoin(Position position) noexcept;
    [[nodiscard]] std::vector<Position> takeEnemySpawns();
    [[nodiscard]] bool setCell(Position position, CellType cell) noexcept;

    [[nodiscard]] int width() const noexcept { return width_; }
    [[nodiscard]] int height() const noexcept { return height_; }

private:
    [[nodiscard]] std::size_t index(Position position) const noexcept;

    int width_;
    int height_;
    Position start_;
    Position exit_;
    std::vector<CellType> cells_;
    std::vector<Position> enemySpawns_;
};

} // namespace maze
