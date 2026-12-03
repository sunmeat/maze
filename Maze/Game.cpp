#include "Game.hpp"

#include "Renderer.hpp"

#include <array>
#include <chrono>
#include <algorithm>
#include <limits>
#include <stdexcept>
#include <thread>
#include <utility>

namespace maze {
namespace {

GameConfig withSeed(GameConfig config, std::uint32_t seed) {
    config.seed = seed;
    return config;
}

std::vector<Enemy> createEnemies(Maze& maze) {
    auto positions = maze.takeEnemySpawns();
    std::vector<Enemy> enemies;
    enemies.reserve(positions.size());
    for (const auto position : positions) {
        enemies.emplace_back(position);
    }
    return enemies;
}

void validateGameConfig(const GameConfig& config) {
    if (config.initialHealth <= 0 || config.enemyDamage < 0 ||
        config.enemyMoveInterval <= std::chrono::milliseconds::zero()) {
        throw std::invalid_argument("Health, enemy damage, and enemy move interval must be valid");
    }
}

WorldSettings settingsFromConfig(const GameConfig& config, std::uint32_t seed) {
    return {config.width, config.height, config.algorithm, config.difficulty, seed};
}

} // namespace

Game::Game(WorldSettings settings)
    : campaignSettings_(settings),
      config_(makeLevelConfig(settings, 1)),
      random_(config_.seed),
      maze_(config_, random_),
      player_(config_.start, config_.initialHealth),
      enemies_(createEnemies(maze_)) {
    validateGameConfig(config_);
}

Game::Game(GameConfig config, std::uint32_t seed)
    : campaignSettings_(settingsFromConfig(config, seed)),
      config_(withSeed(config, seed)),
      random_(seed),
      maze_(config_, random_),
      player_(config_.start, config_.initialHealth),
      enemies_(createEnemies(maze_)) {
    validateGameConfig(config_);
}

Game::Game(GameConfig config, Maze maze, Player player, std::vector<Enemy> enemies,
           std::uint32_t seed)
    : campaignSettings_(settingsFromConfig(config, seed)),
      config_(withSeed(config, seed)),
      random_(seed),
      maze_(std::move(maze)),
      player_(std::move(player)),
      enemies_(std::move(enemies)) {
    validateGameConfig(config_);
}

void Game::advanceLevel() {
    if (status_ != GameStatus::Won) {
        return;
    }
    const int earnedCoins = player_.coins();
    const int nextLevel = config_.level == std::numeric_limits<int>::max()
        ? config_.level
        : config_.level + 1;
    config_ = makeLevelConfig(campaignSettings_, nextLevel);
    random_.seed(config_.seed);
    maze_ = Maze(config_, random_);
    player_ = Player(config_.start, config_.initialHealth);
    player_.collectCoins(earnedCoins);
    enemies_ = createEnemies(maze_);
    status_ = GameStatus::Running;
}

void Game::handleInput(InputAction action) {
    if (status_ != GameStatus::Running) {
        return;
    }
    switch (action) {
    case InputAction::Up: movePlayer(Direction::Up); break;
    case InputAction::Down: movePlayer(Direction::Down); break;
    case InputAction::Left: movePlayer(Direction::Left); break;
    case InputAction::Right: movePlayer(Direction::Right); break;
    case InputAction::Quit: status_ = GameStatus::Quit; break;
    }
}

void Game::movePlayer(Direction direction) {
    const Position destination = player_.position() + offset(direction);
    if (!maze_.isWalkable(destination)) {
        return;
    }

    player_.moveTo(destination);
    resolvePlayerCollision();
    if (maze_.collectCoin(destination)) {
        player_.collectCoin();
    }
    player_.collectCoins(maze_.collectTreasure(destination));
    if (maze_.collectBonus(destination)) {
        player_.heal(25);
    }
    checkGameStatus();
}

void Game::resolvePlayerCollision() {
    const auto collision = std::find_if(
        enemies_.begin(), enemies_.end(),
        [this](const Enemy& enemy) { return enemy.position() == player_.position(); });
    if (collision != enemies_.end()) {
        player_.takeDamage(config_.enemyDamage);
        enemies_.erase(collision);
    }
}

void Game::moveEnemies() {
    if (status_ != GameStatus::Running) {
        return;
    }
    constexpr std::array directions{
        Direction::Up, Direction::Down, Direction::Left, Direction::Right
    };
    std::uniform_int_distribution<std::size_t> directionIndex(0, directions.size() - 1);

    for (auto enemy = enemies_.begin(); enemy != enemies_.end();) {
        const Position current = enemy->position();
        const Position destination = current + offset(directions[directionIndex(random_)]);
        if (!maze_.isWalkable(destination)) {
            ++enemy;
            continue;
        }

        const bool occupied = std::any_of(
            enemies_.begin(), enemies_.end(),
            [destination, &enemy](const Enemy& other) {
                return &other != &*enemy && other.position() == destination;
            });
        if (occupied) {
            ++enemy;
            continue;
        }

        if (destination == player_.position()) {
            player_.takeDamage(config_.enemyDamage);
            enemy = enemies_.erase(enemy);
            checkGameStatus();
            if (status_ != GameStatus::Running) {
                return;
            }
            continue;
        }
        enemy->moveTo(destination);
        ++enemy;
    }
}

void Game::checkGameStatus() noexcept {
    if (!player_.alive()) {
        status_ = GameStatus::Lost;
    } else if (player_.position() == config_.exit) {
        status_ = GameStatus::Won;
    }
}

GameStatus Game::run(InputHandler& input, const Renderer& renderer) {
    using Clock = std::chrono::steady_clock;
    constexpr auto renderInterval = std::chrono::milliseconds(33);
    auto nextEnemyMove = Clock::now() + config_.enemyMoveInterval;
    auto nextRender = Clock::now();

    while (status_ == GameStatus::Running) {
        if (const auto action = input.poll()) {
            handleInput(*action);
        }

        auto now = Clock::now();
        while (status_ == GameStatus::Running && now >= nextEnemyMove) {
            moveEnemies();
            nextEnemyMove += config_.enemyMoveInterval;
        }

        if (now >= nextRender) {
            renderer.render(maze_, player_, enemies_, config_.level, config_.seed,
                            config_.algorithm, config_.difficulty);
            nextRender = now + renderInterval;
        }
        if (status_ == GameStatus::Running) {
            now = Clock::now();
            const auto nextPoll = now + std::chrono::milliseconds(5);
            std::this_thread::sleep_until(std::min(nextEnemyMove, nextPoll));
        }
    }
    return status_;
}

} // namespace maze
