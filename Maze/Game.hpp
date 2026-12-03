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
    Game(GameConfig config, std::uint32_t seed);
    Game(GameConfig config, Maze maze, Player player, std::vector<Enemy> enemies,
         std::uint32_t seed);

    [[nodiscard]] GameStatus run(InputHandler& input, const Renderer& renderer);
    void handleInput(InputAction action);
    void moveEnemies();

    [[nodiscard]] GameStatus status() const noexcept { return status_; }
    [[nodiscard]] const Maze& maze() const noexcept { return maze_; }
    [[nodiscard]] const Player& player() const noexcept { return player_; }
    [[nodiscard]] const std::vector<Enemy>& enemies() const noexcept { return enemies_; }

private:
    void movePlayer(Direction direction);
    void resolvePlayerCollision();
    void checkGameStatus() noexcept;

    GameConfig config_;
    std::mt19937 random_;
    Maze maze_;
    Player player_;
    std::vector<Enemy> enemies_;
    GameStatus status_{GameStatus::Running};
};

} // namespace maze
