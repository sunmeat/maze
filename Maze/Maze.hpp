#pragma once

#include "GameConfig.hpp"

#include <random>
#include <vector>

namespace maze {

enum class CellType {
    Floor,
    Wall,
    Border,
    Coin,
    Treasure,
    Bonus,
    SecretRoom
};

[[nodiscard]] constexpr bool isWalkable(CellType cell) noexcept {
    return cell != CellType::Wall && cell != CellType::Border;
}

class Maze {
public:
    Maze(const GameConfig& config, std::mt19937& random);

    [[nodiscard]] bool contains(Position position) const noexcept;
    [[nodiscard]] bool isWalkable(Position position) const noexcept;
    [[nodiscard]] CellType cellAt(Position position) const noexcept;
    [[nodiscard]] bool collectCoin(Position position) noexcept;
    [[nodiscard]] int collectTreasure(Position position) noexcept;
    [[nodiscard]] bool collectBonus(Position position) noexcept;
    [[nodiscard]] std::vector<Position> takeEnemySpawns();
    [[nodiscard]] bool setCell(Position position, CellType cell) noexcept;
    [[nodiscard]] bool isConnected() const;
    [[nodiscard]] std::vector<Position> walkablePositions() const;

    [[nodiscard]] int width() const noexcept { return width_; }
    [[nodiscard]] int height() const noexcept { return height_; }

private:
    void connectWalkableComponents();
    void addAlternativeRoutes(std::mt19937& random, Difficulty difficulty);
    void addDeadEnds(std::mt19937& random, Difficulty difficulty);
    void addSecretRoom(std::mt19937& random);
    void addTreasures(std::mt19937& random, Difficulty difficulty);
    void addCoins(std::mt19937& random, Difficulty difficulty);
    void addBonuses(std::mt19937& random, Difficulty difficulty);
    void addEnemies(std::mt19937& random, const GameConfig& config);

    int width_;
    int height_;
    Position start_;
    Position exit_;
    std::vector<CellType> cells_;
    std::vector<Position> enemySpawns_;
};

} // namespace maze
