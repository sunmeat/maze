#include "Game.hpp"
#include "Renderer.hpp"

#include <chrono>
#include <cstdint>
#include <random>

int main() {
    maze::Renderer renderer;
    std::random_device randomDevice;

    while (true) {
        const auto seed = static_cast<std::uint32_t>(randomDevice());
        maze::Game game(maze::GameConfig{}, seed);
        maze::GameStatus result;
        {
            maze::InputHandler input;
            result = game.run(input, renderer);
        }

        if (result == maze::GameStatus::Quit) {
            return 0;
        }
        renderer.showResult(result == maze::GameStatus::Won);
        if (!renderer.askToPlayAgain()) {
            return 0;
        }
    }
}
