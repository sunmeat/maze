#pragma once

#include "Enemy.hpp"
#include "GameConfig.hpp"
#include "InputHandler.hpp"
#include "Maze.hpp"
#include "Player.hpp"

#include <cstdint>
#include <random>
#include <vector>

namespace maze {

enum class GameStatus {
    Running,
    Won,
    Lost,
    Quit
};

class Renderer;

class Game {
public:
    explicit Game(WorldSettings settings);
    Game(GameConfig config, std::uint32_t seed);
    Game(GameConfig config, Maze maze, Player player, std::vector<Enemy> enemies,
         std::uint32_t seed);

    [[nodiscard]] GameStatus run(InputHandler& input, const Renderer& renderer);
    void advanceLevel();
    void handleInput(InputAction action);
    void moveEnemies();

    [[nodiscard]] GameStatus status() const noexcept { return status_; }
    [[nodiscard]] const Maze& maze() const noexcept { return maze_; }
    [[nodiscard]] const Player& player() const noexcept { return player_; }
    [[nodiscard]] const std::vector<Enemy>& enemies() const noexcept { return enemies_; }
    [[nodiscard]] int level() const noexcept { return config_.level; }
    [[nodiscard]] std::uint32_t seed() const noexcept { return config_.seed; }
    [[nodiscard]] GenerationAlgorithm algorithm() const noexcept { return config_.algorithm; }
    [[nodiscard]] Difficulty difficulty() const noexcept { return config_.difficulty; }

private:
    void movePlayer(Direction direction);
    void resolvePlayerCollision();
    void checkGameStatus() noexcept;

    WorldSettings campaignSettings_;
    GameConfig config_;
    std::mt19937 random_;
    Maze maze_;
    Player player_;
    std::vector<Enemy> enemies_;
    GameStatus status_{GameStatus::Running};
};

} // namespace maze
