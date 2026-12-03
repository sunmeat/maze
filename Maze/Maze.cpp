#include "Maze.hpp"

#include <algorithm>
#include <limits>
#include <stdexcept>
#include <utility>

namespace maze {
namespace {

std::size_t checkedCellCount(const GameConfig& config) {
    if (config.width < 3 || config.height < 3 ||
        config.width > std::numeric_limits<int>::max() / config.height ||
        config.start.x < 0 || config.start.y < 0 ||
        config.start.x >= config.width || config.start.y >= config.height ||
        config.exit.x < 0 || config.exit.y < 0 ||
        config.exit.x >= config.width || config.exit.y >= config.height) {
        throw std::invalid_argument("Maze dimensions and positions must be valid");
    }
    return static_cast<std::size_t>(config.width) * static_cast<std::size_t>(config.height);
}

} // namespace

Maze::Maze(const GameConfig& config, std::mt19937& random)
    : width_(config.width),
      height_(config.height),
      start_(config.start),
      exit_(config.exit),
      cells_(checkedCellCount(config), CellType::Floor) {
    std::uniform_int_distribution<int> cellType(0, 3);
    std::uniform_int_distribution<int> enemyChance(0, 14);
    std::uniform_int_distribution<int> wallChance(0, 1);

    for (int y = 0; y < height_; ++y) {
        for (int x = 0; x < width_; ++x) {
            const Position position{x, y};
            const bool isBorder = x == 0 || y == 0 || x == width_ - 1 || y == height_ - 1;
            CellType cell = CellType::Floor;
            switch (cellType(random)) {
            case 1:
                if (wallChance(random) == 0) {
                    cell = CellType::Wall;
                }
                break;
            case 2:
                cell = CellType::Coin;
                break;
            case 3:
                if (!isBorder && position != start_ && position != exit_ &&
                    enemyChance(random) == 0) {
                    enemySpawns_.push_back(position);
                }
                break;
            default:
                break;
            }

            if (isBorder) {
                cell = CellType::Border;
            }
            if (position == start_ || position == exit_) {
                cell = CellType::Floor;
            }
            cells_[index(position)] = cell;
        }
    }

    const int routeColumn = exit_.x == width_ - 1
        ? width_ - 2
        : (exit_.x == 0 ? 1 : exit_.x - 1);
    std::vector<Position> safeRoute{start_};
    Position current = start_;
    const auto appendTo = [&safeRoute, &current](Position destination) {
        while (current.x != destination.x) {
            current.x += current.x < destination.x ? 1 : -1;
            safeRoute.push_back(current);
        }
        while (current.y != destination.y) {
            current.y += current.y < destination.y ? 1 : -1;
            safeRoute.push_back(current);
        }
    };
    appendTo({routeColumn, start_.y});
    appendTo({routeColumn, exit_.y});
    appendTo(exit_);

    for (const auto position : safeRoute) {
        cells_[index(position)] = CellType::Floor;
    }
    std::erase_if(enemySpawns_, [&safeRoute](Position position) {
        return std::find(safeRoute.begin(), safeRoute.end(), position) != safeRoute.end();
    });
}

bool Maze::contains(Position position) const noexcept {
    return position.x >= 0 && position.y >= 0 &&
           position.x < width_ && position.y < height_;
}

bool Maze::isWalkable(Position position) const noexcept {
    const auto cell = cellAt(position);
    return cell != CellType::Wall && cell != CellType::Border && contains(position);
}

CellType Maze::cellAt(Position position) const noexcept {
    if (!contains(position)) {
        return CellType::Border;
    }
    return cells_[index(position)];
}

bool Maze::collectCoin(Position position) noexcept {
    if (!contains(position) || cells_[index(position)] != CellType::Coin) {
        return false;
    }
    cells_[index(position)] = CellType::Floor;
    return true;
}

std::vector<Position> Maze::takeEnemySpawns() {
    return std::exchange(enemySpawns_, {});
}

bool Maze::setCell(Position position, CellType cell) noexcept {
    if (!contains(position)) {
        return false;
    }
    cells_[index(position)] = cell;
    return true;
}

std::size_t Maze::index(Position position) const noexcept {
    return static_cast<std::size_t>(position.y * width_ + position.x);
}

} // namespace maze
