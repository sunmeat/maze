#pragma once

#include "Position.hpp"

namespace maze {

class Enemy {
public:
    explicit Enemy(Position position) noexcept : position_(position) {}

    [[nodiscard]] Position position() const noexcept { return position_; }
    void moveTo(Position position) noexcept { position_ = position; }

private:
    Position position_;
};

} // namespace maze
