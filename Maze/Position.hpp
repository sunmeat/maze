#pragma once

namespace maze {

struct Position {
    int x{};
    int y{};

    friend constexpr bool operator==(Position, Position) = default;
};

enum class Direction {
    Up,
    Down,
    Left,
    Right
};

[[nodiscard]] constexpr Position offset(Direction direction) noexcept {
    switch (direction) {
    case Direction::Up: return {0, -1};
    case Direction::Down: return {0, 1};
    case Direction::Left: return {-1, 0};
    case Direction::Right: return {1, 0};
    }
    return {};
}

[[nodiscard]] constexpr Position operator+(Position lhs, Position rhs) noexcept {
    return {lhs.x + rhs.x, lhs.y + rhs.y};
}

} // namespace maze
