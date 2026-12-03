#include "Player.hpp"

#include <algorithm>

namespace maze {

void Player::takeDamage(int damage) noexcept {
    health_ = std::max(0, health_ - std::max(0, damage));
}

void Player::heal(int amount) noexcept {
    health_ += std::min(maxHealth_ - health_, std::max(0, amount));
}

} // namespace maze
