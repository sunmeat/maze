#include "Maze.hpp"

#include "Random.hpp"
#include "WorldGenerator.hpp"

#include <algorithm>
#include <array>
#include <cstdlib>
#include <deque>
#include <limits>
#include <numeric>
#include <stdexcept>
#include <utility>

namespace maze {
namespace {

constexpr std::array<Position, 4> directions{{
    {0, -1}, {0, 1}, {-1, 0}, {1, 0}
}};

[[nodiscard]] std::size_t checkedCellCount(const GameConfig& config) {
    if (config.width < 3 || config.height < 3 ||
        config.width > std::numeric_limits<int>::max() / config.height ||
        config.start.x < 0 || config.start.y < 0 ||
        config.start.x >= config.width || config.start.y >= config.height ||
        config.exit.x < 0 || config.exit.y < 0 ||
        config.exit.x >= config.width || config.exit.y >= config.height ||
        config.level < 1) {
        throw std::invalid_argument("Maze dimensions, positions, and level must be valid");
    }
    return static_cast<std::size_t>(config.width) * static_cast<std::size_t>(config.height);
}

[[nodiscard]] int cellIndex(Position position, int width) noexcept {
    return position.y * width + position.x;
}

[[nodiscard]] int nearestNodeCoordinate(int coordinate, int limit) noexcept {
    const int value = ((coordinate - 1) / 2) * 2 + 1;
    return std::clamp(value, 1, limit - 2);
}

[[nodiscard]] int manhattanDistance(Position first, Position second) noexcept {
    return std::abs(first.x - second.x) + std::abs(first.y - second.y);
}

} // namespace

Maze::Maze(const GameConfig& config, std::mt19937& random)
    : width_(config.width),
      height_(config.height),
      start_(config.start),
      exit_(config.exit),
      cells_(checkedCellCount(config), CellType::Wall) {
    for (int y = 0; y < height_; ++y) {
        for (int x = 0; x < width_; ++x) {
            if (x == 0 || y == 0 || x == width_ - 1 || y == height_ - 1) {
                cells_[cellIndex({x, y}, width_)] = CellType::Border;
            }
        }
    }

    const auto strategy = makeGenerationStrategy(config.algorithm);
    strategy->generate(width_, height_, cells_, random, config.difficulty);

    const auto carveLine = [this](Position from, Position to) {
        Position current = from;
        cells_[cellIndex(current, width_)] = CellType::Floor;
        while (current.x != to.x) {
            current.x += current.x < to.x ? 1 : -1;
            cells_[cellIndex(current, width_)] = CellType::Floor;
        }
        while (current.y != to.y) {
            current.y += current.y < to.y ? 1 : -1;
            cells_[cellIndex(current, width_)] = CellType::Floor;
        }
    };

    const Position startAnchor{
        nearestNodeCoordinate(start_.x == 0 ? 1 : start_.x, width_),
        nearestNodeCoordinate(start_.y, height_)
    };
    const Position exitAnchor{
        nearestNodeCoordinate(exit_.x == width_ - 1 ? width_ - 2 : exit_.x, width_),
        nearestNodeCoordinate(exit_.y, height_)
    };
    carveLine(start_, startAnchor);
    carveLine(exit_, exitAnchor);
    connectWalkableComponents();
    addAlternativeRoutes(random, config.difficulty);
    addDeadEnds(random, config.difficulty);
    addSecretRoom(random);
    connectWalkableComponents();
    addTreasures(random, config.difficulty);
    addCoins(random, config.difficulty);
    addBonuses(random, config.difficulty);
    addEnemies(random, config);
}

bool Maze::contains(Position position) const noexcept {
    return position.x >= 0 && position.y >= 0 &&
           position.x < width_ && position.y < height_;
}

bool Maze::isWalkable(Position position) const noexcept {
    return contains(position) && maze::isWalkable(cellAt(position));
}

CellType Maze::cellAt(Position position) const noexcept {
    if (!contains(position)) {
        return CellType::Border;
    }
    return cells_[static_cast<std::size_t>(cellIndex(position, width_))];
}

bool Maze::collectCoin(Position position) noexcept {
    if (!contains(position) || cells_[cellIndex(position, width_)] != CellType::Coin) {
        return false;
    }
    cells_[cellIndex(position, width_)] = CellType::Floor;
    return true;
}

int Maze::collectTreasure(Position position) noexcept {
    if (!contains(position) || cells_[cellIndex(position, width_)] != CellType::Treasure) {
        return 0;
    }
    cells_[cellIndex(position, width_)] = CellType::Floor;
    return 5;
}

bool Maze::collectBonus(Position position) noexcept {
    if (!contains(position) || cells_[cellIndex(position, width_)] != CellType::Bonus) {
        return false;
    }
    cells_[cellIndex(position, width_)] = CellType::Floor;
    return true;
}

std::vector<Position> Maze::takeEnemySpawns() {
    return std::exchange(enemySpawns_, {});
}

bool Maze::setCell(Position position, CellType cell) noexcept {
    if (!contains(position)) {
        return false;
    }
    cells_[cellIndex(position, width_)] = cell;
    return true;
}

bool Maze::isConnected() const {
    if (!contains(start_) || !contains(exit_) || !isWalkable(start_) || !isWalkable(exit_)) {
        return false;
    }
    std::vector<bool> visited(cells_.size());
    std::deque<Position> queue{start_};
    visited[cellIndex(start_, width_)] = true;
    int reached = 0;
    bool foundExit = false;

    while (!queue.empty()) {
        const Position current = queue.front();
        queue.pop_front();
        ++reached;
        foundExit = foundExit || current == exit_;
        for (const Position direction : directions) {
            const Position next = current + direction;
            if (!isWalkable(next)) continue;
            const int index = cellIndex(next, width_);
            if (!visited[index]) {
                visited[index] = true;
                queue.push_back(next);
            }
        }
    }

    const auto walkableCount = std::count_if(
        cells_.begin(), cells_.end(), [](CellType cell) { return maze::isWalkable(cell); });
    return foundExit && reached == walkableCount;
}

std::vector<Position> Maze::walkablePositions() const {
    std::vector<Position> positions;
    for (int y = 0; y < height_; ++y) {
        for (int x = 0; x < width_; ++x) {
            if (isWalkable({x, y})) {
                positions.push_back({x, y});
            }
        }
    }
    return positions;
}

void Maze::connectWalkableComponents() {
    while (true) {
        std::vector<bool> reachable(cells_.size());
        std::deque<Position> queue{start_};
        reachable[cellIndex(start_, width_)] = true;
        while (!queue.empty()) {
            const Position current = queue.front();
            queue.pop_front();
            for (const Position direction : directions) {
                const Position next = current + direction;
                if (!isWalkable(next)) continue;
                const int index = cellIndex(next, width_);
                if (!reachable[index]) {
                    reachable[index] = true;
                    queue.push_back(next);
                }
            }
        }

        Position isolated{-1, -1};
        for (int y = 1; y < height_ - 1 && isolated.x < 0; ++y) {
            for (int x = 1; x < width_ - 1; ++x) {
                const Position candidate{x, y};
                if (isWalkable(candidate) && !reachable[cellIndex(candidate, width_)]) {
                    isolated = candidate;
                    break;
                }
            }
        }
        if (isolated.x < 0) {
            return;
        }

        std::vector<int> previous(cells_.size(), -1);
        std::deque<Position> search{isolated};
        previous[cellIndex(isolated, width_)] = cellIndex(isolated, width_);
        Position join{-1, -1};
        while (!search.empty() && join.x < 0) {
            const Position current = search.front();
            search.pop_front();
            for (const Position direction : directions) {
                const Position next = current + direction;
                if (next.x <= 0 || next.y <= 0 || next.x >= width_ - 1 ||
                    next.y >= height_ - 1) {
                    continue;
                }
                const int nextIndex = cellIndex(next, width_);
                if (previous[nextIndex] != -1) continue;
                previous[nextIndex] = cellIndex(current, width_);
                if (reachable[nextIndex]) {
                    join = next;
                    break;
                }
                search.push_back(next);
            }
        }
        if (join.x < 0) {
            throw std::logic_error("Unable to connect generated maze components");
        }
        Position current = join;
        while (current != isolated) {
            cells_[cellIndex(current, width_)] = CellType::Floor;
            const int previousIndex = previous[cellIndex(current, width_)];
            current = {previousIndex % width_, previousIndex / width_};
        }
        cells_[cellIndex(isolated, width_)] = CellType::Floor;
    }
}

void Maze::addAlternativeRoutes(std::mt19937& random, Difficulty difficulty) {
    std::vector<Position> candidates;
    for (int y = 1; y < height_ - 1; ++y) {
        for (int x = 1; x < width_ - 1; ++x) {
            if (cellAt({x, y}) != CellType::Wall) continue;
            const bool horizontal = isWalkable({x - 1, y}) && isWalkable({x + 1, y});
            const bool vertical = isWalkable({x, y - 1}) && isWalkable({x, y + 1});
            if (horizontal || vertical) {
                candidates.push_back({x, y});
            }
        }
    }
    deterministicShuffle(candidates, random);
    const int routeCount = 1 + difficultyIndex(difficulty) * 2;
    for (int i = 0; i < routeCount && i < static_cast<int>(candidates.size()); ++i) {
        cells_[cellIndex(candidates[i], width_)] = CellType::Floor;
    }
}

void Maze::addDeadEnds(std::mt19937& random, Difficulty difficulty) {
    std::vector<Position> candidates;
    for (int y = 1; y < height_ - 1; ++y) {
        for (int x = 1; x < width_ - 1; ++x) {
            const Position position{x, y};
            if (cellAt(position) != CellType::Wall ||
                manhattanDistance(position, start_) < 4) {
                continue;
            }
            int adjacent = 0;
            for (const Position direction : directions) {
                adjacent += isWalkable(position + direction);
            }
            if (adjacent == 1) candidates.push_back(position);
        }
    }
    deterministicShuffle(candidates, random);
    const int count = 1 + difficultyIndex(difficulty);
    for (int i = 0; i < count && i < static_cast<int>(candidates.size()); ++i) {
        cells_[cellIndex(candidates[i], width_)] = CellType::Floor;
    }
}

void Maze::addSecretRoom(std::mt19937& random) {
    if (width_ < 7 || height_ < 7) return;
    std::vector<Position> candidates;
    std::vector<Position> fallback;
    for (int y = 2; y <= height_ - 5; ++y) {
        for (int x = 2; x <= width_ - 5; ++x) {
            const Position center{x + 1, y + 1};
            if (manhattanDistance(center, start_) < 5 ||
                manhattanDistance(center, exit_) < 5) {
                continue;
            }
            fallback.push_back({x, y});
            int wallCount = 0;
            for (int dy = 0; dy < 3; ++dy) {
                for (int dx = 0; dx < 3; ++dx) {
                    wallCount += cellAt({x + dx, y + dy}) == CellType::Wall;
                }
            }
            if (wallCount >= 5) {
                candidates.push_back({x, y});
            }
        }
    }
    if (candidates.empty()) {
        candidates = std::move(fallback);
    }
    if (candidates.empty()) return;

    const Position room = candidates[randomIndex(random, candidates.size())];
    Position doorway{room.x + 1, room.y};
    int bestDistance = std::numeric_limits<int>::max();
    for (int y = 1; y < height_ - 1; ++y) {
        for (int x = 1; x < width_ - 1; ++x) {
            if (x >= room.x && x <= room.x + 2 && y >= room.y && y <= room.y + 2) continue;
            const Position candidate{x, y};
            if (!isWalkable(candidate)) continue;
            const int distance = std::min({
                std::abs(x - (room.x - 1)) + std::abs(y - room.y - 1),
                std::abs(x - (room.x + 3)) + std::abs(y - room.y - 1),
                std::abs(x - room.x - 1) + std::abs(y - (room.y - 1)),
                std::abs(x - room.x - 1) + std::abs(y - (room.y + 3))
            });
            if (distance < bestDistance) {
                bestDistance = distance;
                doorway = candidate;
            }
        }
    }

    const Position nearest{
        std::clamp(doorway.x, room.x, room.x + 2),
        std::clamp(doorway.y, room.y, room.y + 2)
    };
    Position current = doorway;
    while (current.x != nearest.x) {
        current.x += current.x < nearest.x ? 1 : -1;
        cells_[cellIndex(current, width_)] = CellType::Floor;
    }
    while (current.y != nearest.y) {
        current.y += current.y < nearest.y ? 1 : -1;
        cells_[cellIndex(current, width_)] = CellType::Floor;
    }
    for (int y = room.y; y < room.y + 3; ++y) {
        for (int x = room.x; x < room.x + 3; ++x) {
            cells_[cellIndex({x, y}, width_)] = CellType::SecretRoom;
        }
    }
    cells_[cellIndex(nearest, width_)] = CellType::Floor;
}

void Maze::addTreasures(std::mt19937& random, Difficulty difficulty) {
    std::vector<Position> deadEnds;
    std::vector<Position> floorCells;
    for (int y = 1; y < height_ - 1; ++y) {
        for (int x = 1; x < width_ - 1; ++x) {
            const Position position{x, y};
            if (cellAt(position) != CellType::Floor ||
                manhattanDistance(position, start_) < 4) {
                continue;
            }
            int adjacent = 0;
            for (const Position direction : directions) {
                adjacent += isWalkable(position + direction);
            }
            floorCells.push_back(position);
            if (adjacent == 1) deadEnds.push_back(position);
        }
    }
    deterministicShuffle(deadEnds, random);
    deterministicShuffle(floorCells, random);
    const int count = 1 + difficultyIndex(difficulty);
    for (int i = 0; i < count && i < static_cast<int>(deadEnds.size()); ++i) {
        cells_[cellIndex(deadEnds[i], width_)] = CellType::Treasure;
    }
    if (std::none_of(cells_.begin(), cells_.end(),
                     [](CellType cell) { return cell == CellType::Treasure; }) &&
        !floorCells.empty()) {
        cells_[cellIndex(floorCells.front(), width_)] = CellType::Treasure;
    }
}

void Maze::addBonuses(std::mt19937& random, Difficulty difficulty) {
    std::vector<Position> candidates;
    for (int y = 1; y < height_ - 1; ++y) {
        for (int x = 1; x < width_ - 1; ++x) {
            const Position position{x, y};
            if (cellAt(position) == CellType::Floor &&
                manhattanDistance(position, start_) >= 4) {
                candidates.push_back(position);
            }
        }
    }
    deterministicShuffle(candidates, random);
    const int count = 1 + difficultyIndex(difficulty);
    for (int i = 0; i < count && i < static_cast<int>(candidates.size()); ++i) {
        cells_[cellIndex(candidates[i], width_)] = CellType::Bonus;
    }
}

void Maze::addCoins(std::mt19937& random, Difficulty difficulty) {
    std::vector<Position> candidates;
    for (int y = 1; y < height_ - 1; ++y) {
        for (int x = 1; x < width_ - 1; ++x) {
            const Position position{x, y};
            if (cellAt(position) == CellType::Floor &&
                manhattanDistance(position, start_) >= 3) {
                candidates.push_back(position);
            }
        }
    }
    deterministicShuffle(candidates, random);
    const int count = 3 + difficultyIndex(difficulty) * 2;
    for (int i = 0; i < count && i < static_cast<int>(candidates.size()); ++i) {
        cells_[cellIndex(candidates[i], width_)] = CellType::Coin;
    }
}

void Maze::addEnemies(std::mt19937& random, const GameConfig& config) {
    std::vector<Position> candidates;
    for (int y = 1; y < height_ - 1; ++y) {
        for (int x = 1; x < width_ - 1; ++x) {
            const Position position{x, y};
            if (cellAt(position) == CellType::Floor &&
                manhattanDistance(position, start_) >= 5) {
                candidates.push_back(position);
            }
        }
    }
    deterministicShuffle(candidates, random);
    const int count = 1 + difficultyIndex(config.difficulty) * 2 + config.level - 1;
    const int spawnCount = std::min(count, static_cast<int>(candidates.size()));
    enemySpawns_.assign(candidates.begin(), candidates.begin() + spawnCount);
}

} // namespace maze
