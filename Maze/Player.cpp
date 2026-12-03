#include "Player.hpp"

#include <algorithm>

namespace maze {

void Player::takeDamage(int damage) noexcept {
    health_ = std::max(0, health_ - std::max(0, damage));
}

} // namespace maze
