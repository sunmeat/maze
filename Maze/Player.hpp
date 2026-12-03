#pragma once

#include "Position.hpp"

namespace maze {

class Player {
public:
    Player(Position position, int health) noexcept
        : position_(position), health_(health), maxHealth_(health) {}

    [[nodiscard]] Position position() const noexcept { return position_; }
    [[nodiscard]] int health() const noexcept { return health_; }
    [[nodiscard]] int coins() const noexcept { return coins_; }
    [[nodiscard]] bool alive() const noexcept { return health_ > 0; }

    void moveTo(Position position) noexcept { position_ = position; }
    void collectCoin() noexcept { ++coins_; }
    void collectCoins(int amount) noexcept { coins_ += amount > 0 ? amount : 0; }
    void heal(int amount) noexcept;
    void takeDamage(int damage) noexcept;

private:
    Position position_;
    int health_;
    int maxHealth_;
    int coins_{};
};

} // namespace maze
