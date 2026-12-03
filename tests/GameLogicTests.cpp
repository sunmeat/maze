#include "Game.hpp"

#include <cstdlib>
#include <iostream>
#include <random>
#include <string_view>
#include <utility>
#include <vector>

namespace {

void require(bool condition, std::string_view message) {
    if (!condition) {
        std::cerr << "FAILED: " << message << '\n';
        std::exit(EXIT_FAILURE);
    }
}

maze::GameConfig testConfig() {
    maze::GameConfig config;
    config.width = 6;
    config.height = 5;
    config.start = {1, 1};
    config.exit = {4, 3};
    config.initialHealth = 100;
    config.enemyDamage = 20;
    return config;
}

maze::Maze openMaze(const maze::GameConfig& config) {
    std::mt19937 random(17);
    maze::Maze result(config, random);
    for (int y = 0; y < config.height; ++y) {
        for (int x = 0; x < config.width; ++x) {
            require(result.setCell({x, y}, maze::CellType::Floor), "floor placement succeeds");
        }
    }
    return result;
}

void testBoundariesAndCoinCollection() {
    const auto config = testConfig();
    auto board = openMaze(config);
    require(!board.contains({-1, 0}), "negative coordinates are outside the maze");
    require(!board.isWalkable({config.width, 2}), "right edge is not walkable");
    require(!board.collectCoin({config.width, 2}), "collecting outside the maze is safe");
    require(board.setCell({2, 1}, maze::CellType::Wall), "wall placement succeeds in bounds");
    require(!board.isWalkable({2, 1}), "walls block movement");
    require(board.setCell({2, 1}, maze::CellType::Coin), "coin placement succeeds in bounds");
    require(board.collectCoin({2, 1}), "coin can be collected");
    require(!board.collectCoin({2, 1}), "a collected coin cannot be collected twice");
}

void testGeneratedMazeKeepsExitRouteOpen() {
    const maze::GameConfig config;
    for (std::uint32_t seed = 0; seed < 20; ++seed) {
        std::mt19937 random(seed);
        maze::Maze board(config, random);
        const auto enemies = board.takeEnemySpawns();
        for (int x = config.start.x; x < config.exit.x - 1; ++x) {
            require(board.isWalkable({x, config.start.y}), "generated route stays open");
        }
        for (int y = config.start.y; y <= config.exit.y; ++y) {
            require(board.isWalkable({config.exit.x - 1, y}), "exit access route stays open");
        }
        require(board.isWalkable(config.exit), "generated exit stays open");
        for (const auto enemy : enemies) {
            const bool onOpenRoute =
                (enemy.y == config.start.y && enemy.x <= config.exit.x - 1) ||
                (enemy.x == config.exit.x - 1 &&
                 enemy.y >= config.start.y && enemy.y <= config.exit.y) ||
                enemy == config.exit;
            require(!onOpenRoute, "enemy is not spawned on the route to the exit");
        }
    }
}

void testPlayerEnteringEnemy() {
    const auto config = testConfig();
    auto board = openMaze(config);
    maze::Game game(config, std::move(board), maze::Player(config.start, config.initialHealth),
                    {maze::Enemy({2, 1})}, 7);

    game.handleInput(maze::InputAction::Right);
    require(game.player().position() == maze::Position{2, 1}, "player enters enemy's cell");
    require(game.player().health() == 80, "player is damaged when moving into an enemy");
    require(game.enemies().empty(), "enemy is removed after the collision");
}

void testPlayerCannotLeaveMaze() {
    auto config = testConfig();
    config.start = {0, 2};
    auto board = openMaze(config);
    maze::Game game(config, std::move(board), maze::Player(config.start, config.initialHealth), {},
                    9);

    game.handleInput(maze::InputAction::Left);
    require(game.player().position() == config.start, "player cannot move beyond the maze edge");
}

void testExitWins() {
    const auto config = testConfig();
    auto board = openMaze(config);
    maze::Game game(config, std::move(board), maze::Player({3, 3}, config.initialHealth), {}, 11);

    game.handleInput(maze::InputAction::Right);
    require(game.status() == maze::GameStatus::Won, "reaching the exit wins the game");
}

void testEnemyEnteringPlayer() {
    const auto config = testConfig();
    auto board = openMaze(config);
    require(board.setCell({2, 2}, maze::CellType::Wall), "left escape blocked");
    require(board.setCell({4, 2}, maze::CellType::Wall), "right escape blocked");
    require(board.setCell({3, 3}, maze::CellType::Wall), "lower escape blocked");
    maze::Game game(config, std::move(board), maze::Player({3, 1}, config.initialHealth),
                    {maze::Enemy({3, 2})}, 1);

    for (int attempt = 0; attempt < 100 && !game.enemies().empty(); ++attempt) {
        game.moveEnemies();
    }
    require(game.player().health() == 80, "player is damaged when an enemy moves into them");
    require(game.enemies().empty(), "enemy is removed after moving into the player");
}

void testEnemyMovementPreservesCoin() {
    const auto config = testConfig();
    auto board = openMaze(config);
    require(board.setCell({3, 3}, maze::CellType::Coin), "coin placement succeeds");
    maze::Game game(config, std::move(board), maze::Player(config.start, config.initialHealth),
                    {maze::Enemy({3, 3})}, 2);

    game.moveEnemies();
    require(game.maze().cellAt({3, 3}) == maze::CellType::Coin,
            "moving an enemy does not erase the coin beneath it");
}

void testHealthNeverGoesNegative() {
    maze::Player player({1, 1}, 10);
    player.takeDamage(30);
    require(player.health() == 0 && !player.alive(), "health is clamped at zero");
}

} // namespace

int main() {
    testBoundariesAndCoinCollection();
    testGeneratedMazeKeepsExitRouteOpen();
    testPlayerEnteringEnemy();
    testPlayerCannotLeaveMaze();
    testExitWins();
    testEnemyEnteringPlayer();
    testEnemyMovementPreservesCoin();
    testHealthNeverGoesNegative();
    std::cout << "All maze logic tests passed\n";
}
