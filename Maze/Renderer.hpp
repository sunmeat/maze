#pragma once

#include "Enemy.hpp"
#include "Maze.hpp"
#include "Player.hpp"

#include <memory>
#include <vector>

namespace maze {

class Renderer {
public:
    Renderer();
    ~Renderer();

    Renderer(const Renderer&) = delete;
    Renderer& operator=(const Renderer&) = delete;

    void render(const Maze& maze, const Player& player, const std::vector<Enemy>& enemies) const;
    void showResult(bool won) const;
    [[nodiscard]] bool askToPlayAgain() const;

private:
    class Impl;
    std::unique_ptr<Impl> implementation_;
};

} // namespace maze
