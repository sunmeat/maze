#include "Game.hpp"
#include "MainMenu.hpp"
#include "WorldGenerator.hpp"

#include <array>
#include <cstdlib>
#include <deque>
#include <iostream>
#include <sstream>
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
        require(board.isConnected(), "generated start and exit are connected by BFS");
        require(board.isWalkable(config.exit), "generated exit stays open");
        for (const auto enemy : enemies) {
            require(std::abs(enemy.x - config.start.x) +
                        std::abs(enemy.y - config.start.y) >= 5,
                    "enemy is not spawned next to the start");
        }
    }
}

void testAllGenerationStrategiesAcrossSeeds() {
    constexpr std::array algorithms{
        maze::GenerationAlgorithm::RecursiveBacktracking,
        maze::GenerationAlgorithm::RandomizedPrim,
        maze::GenerationAlgorithm::RandomizedKruskal,
        maze::GenerationAlgorithm::Wilson,
        maze::GenerationAlgorithm::CellularAutomata
    };
    maze::GameConfig config;
    config.width = 31;
    config.height = 17;
    config.start = {0, 2};
    config.exit = {30, 14};

    for (const auto algorithm : algorithms) {
        config.algorithm = algorithm;
        for (std::uint32_t seed = 0; seed < 1000; ++seed) {
            config.seed = seed;
            std::mt19937 random(seed);
            maze::Maze world(config, random);
            require(world.isConnected(), "BFS finds exit and confirms all walkable cells connect");

            for (int y = 0; y < config.height; ++y) {
                for (int x = 0; x < config.width; ++x) {
                    const maze::Position position{x, y};
                    const bool boundary = x == 0 || y == 0 ||
                                          x == config.width - 1 || y == config.height - 1;
                    if (boundary && position != config.start && position != config.exit) {
                        require(world.cellAt(position) == maze::CellType::Border,
                                "generated border contains no open object cells");
                    }
                    const auto cell = world.cellAt(position);
                    if (cell == maze::CellType::Coin || cell == maze::CellType::Treasure ||
                        cell == maze::CellType::Bonus || cell == maze::CellType::SecretRoom) {
                        require(world.isWalkable(position), "every placed reward/secret is walkable");
                    }
                }
            }

            const auto enemies = world.takeEnemySpawns();
            require(enemies.size() <= static_cast<std::size_t>(
                        1 + maze::difficultyIndex(config.difficulty) * 2 + config.level - 1),
                    "enemy count is capped by the difficulty configuration");
            for (std::size_t i = 0; i < enemies.size(); ++i) {
                const auto enemy = enemies[i];
                require(world.contains(enemy) && world.cellAt(enemy) == maze::CellType::Floor,
                        "enemy spawns only on a valid unoccupied floor cell");
                require(std::abs(enemy.x - config.start.x) +
                            std::abs(enemy.y - config.start.y) >= 5,
                        "enemies never spawn close to the hero");
                for (std::size_t j = i + 1; j < enemies.size(); ++j) {
                    require(enemy != enemies[j], "enemy spawn positions are unique");
                }
            }

            const auto positions = world.walkablePositions();
            int deadEndCount = 0;
            int secretCellCount = 0;
            int treasureCount = 0;
            int bonusCount = 0;
            int coinCount = 0;
            int edgeCount = 0;
            for (const auto position : positions) {
                int adjacent = 0;
                for (const auto direction : std::array<maze::Position, 4>{
                         maze::Position{0, -1}, maze::Position{0, 1},
                         maze::Position{-1, 0}, maze::Position{1, 0}}) {
                    adjacent += world.isWalkable(position + direction);
                }
                deadEndCount += adjacent == 1;
                secretCellCount += world.cellAt(position) == maze::CellType::SecretRoom;
                treasureCount += world.cellAt(position) == maze::CellType::Treasure;
                bonusCount += world.cellAt(position) == maze::CellType::Bonus;
                coinCount += world.cellAt(position) == maze::CellType::Coin;
                edgeCount += world.isWalkable(position + maze::Position{1, 0});
                edgeCount += world.isWalkable(position + maze::Position{0, 1});
            }
            require(deadEndCount > 0, "world includes dead ends");
            if (secretCellCount < 8) {
                std::cerr << "Missing secret room for " << maze::algorithmName(algorithm)
                          << " seed " << seed << '\n';
            }
            require(secretCellCount >= 8, "world includes a connected secret room");
            require(treasureCount > 0, "world includes treasure");
            require(bonusCount > 0, "world includes bonus pickups");
            require(coinCount > 0, "world retains the original coin collectibles");
            require(edgeCount >= static_cast<int>(positions.size()),
                    "world includes alternative routes");

            if (seed == 0 || seed == 517 || seed == 999) {
                std::mt19937 repeatedRandom(seed);
                maze::Maze repeated(config, repeatedRandom);
                for (int y = 0; y < config.height; ++y) {
                    for (int x = 0; x < config.width; ++x) {
                        require(world.cellAt({x, y}) == repeated.cellAt({x, y}),
                                "the same algorithm and seed reproduce the same world");
                    }
                }
                require(enemies == repeated.takeEnemySpawns(),
                        "the same algorithm and seed reproduce enemy placements");
            }
        }
    }
}

void testMainMenuAndCampaignProgression() {
    std::istringstream input{"4\n13\n11\n1\n123456\n"};
    std::ostringstream output;
    const auto settings = maze::MainMenu{}.configure(input, output, 99);
    require(settings.has_value(), "main menu returns selected world settings");
    require(settings->algorithm == maze::GenerationAlgorithm::Wilson,
            "main menu selects the requested generation strategy");
    require(settings->width == 13 && settings->height == 11,
            "main menu accepts custom dimensions");
    require(settings->difficulty == maze::Difficulty::Easy && settings->seed == 123456,
            "main menu accepts difficulty and a reproducible seed");

    maze::Game game(*settings);
    require(game.level() == 1 && game.seed() == settings->seed,
            "campaign begins at level one with the selected seed");

    constexpr std::array directions{
        maze::Position{0, -1}, maze::Position{0, 1},
        maze::Position{-1, 0}, maze::Position{1, 0}
    };
    constexpr std::array actions{
        maze::InputAction::Up, maze::InputAction::Down,
        maze::InputAction::Left, maze::InputAction::Right
    };
    const auto width = game.maze().width();
    const auto height = game.maze().height();
    const auto index = [width](maze::Position position) {
        return position.y * width + position.x;
    };
    std::vector<int> previous(static_cast<std::size_t>(width * height), -1);
    std::vector<int> previousAction(previous.size(), -1);
    const auto exit = maze::makeLevelConfig(*settings, 1).exit;
    std::deque<maze::Position> queue{game.player().position()};
    previous[index(game.player().position())] = index(game.player().position());
    while (!queue.empty() && previous[index(exit)] == -1) {
        const auto current = queue.front();
        queue.pop_front();
        for (std::size_t direction = 0; direction < directions.size(); ++direction) {
            const auto next = current + directions[direction];
            if (!game.maze().isWalkable(next) || previous[index(next)] != -1) continue;
            previous[index(next)] = index(current);
            previousAction[index(next)] = static_cast<int>(direction);
            queue.push_back(next);
        }
    }

    std::vector<maze::InputAction> path;
    for (auto current = exit; current != game.player().position();) {
        const int action = previousAction[index(current)];
        require(action >= 0, "campaign BFS found a path to the exit");
        path.push_back(actions[static_cast<std::size_t>(action)]);
        const int prior = previous[index(current)];
        current = {prior % width, prior / width};
    }
    for (auto action = path.rbegin(); action != path.rend(); ++action) {
        game.handleInput(*action);
    }
    require(game.status() == maze::GameStatus::Won, "reaching the exit completes the level");

    game.advanceLevel();
    require(game.level() == 2 && game.status() == maze::GameStatus::Running,
            "campaign advances sequentially after a win");
    require(game.difficulty() == maze::Difficulty::Normal,
            "difficulty increases after the first level");
    require(game.maze().width() == 15 && game.maze().height() == 13,
            "world dimensions grow with campaign progression");
    require(game.seed() == settings->seed + 0x9e3779b9U,
            "each level receives a deterministic derived seed");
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

void testTreasureAndHealthBonus() {
    const auto config = testConfig();
    auto board = openMaze(config);
    require(board.setCell({2, 1}, maze::CellType::Treasure), "treasure placement succeeds");
    require(board.setCell({3, 1}, maze::CellType::Bonus), "bonus placement succeeds");
    maze::Game game(config, std::move(board), maze::Player(config.start, config.initialHealth),
                    {maze::Enemy({2, 1})}, 21);

    game.handleInput(maze::InputAction::Right);
    require(game.player().coins() == 5 && game.player().health() == 80,
            "treasure awards coins while the same cell resolves an enemy collision");
    game.handleInput(maze::InputAction::Right);
    require(game.player().health() == 100, "health bonus restores player health");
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

int main(int argc, char** argv) {
    if (argc > 1 && std::string_view(argv[1]) == "--generation-seed-sweep") {
        testAllGenerationStrategiesAcrossSeeds();
        std::cout << "All 5,000 procedural generation seed checks passed\n";
        return 0;
    }

    testBoundariesAndCoinCollection();
    testGeneratedMazeKeepsExitRouteOpen();
    testMainMenuAndCampaignProgression();
    testPlayerEnteringEnemy();
    testTreasureAndHealthBonus();
    testPlayerCannotLeaveMaze();
    testExitWins();
    testEnemyEnteringPlayer();
    testEnemyMovementPreservesCoin();
    testHealthNeverGoesNegative();
    std::cout << "All maze logic tests passed\n";
}
