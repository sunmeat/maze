#include "Game.hpp"
#include "MainMenu.hpp"
#include "Renderer.hpp"

#include <iostream>
#include <random>

int main() {
    maze::Renderer renderer;
    maze::MainMenu menu;
    std::random_device randomDevice;

    while (true) {
        const auto seed = static_cast<std::uint32_t>(randomDevice());
        const auto settings = menu.configure(std::cin, std::cout, seed);
        if (!settings) {
            return 0;
        }

        maze::Game game(*settings);
        maze::GameStatus result{maze::GameStatus::Running};
        {
            maze::InputHandler input;
            while (result == maze::GameStatus::Running) {
                result = game.run(input, renderer);
                if (result == maze::GameStatus::Won) {
                    renderer.showLevelComplete(game.level() + 1);
                    game.advanceLevel();
                    result = maze::GameStatus::Running;
                }
            }
        }

        if (result == maze::GameStatus::Quit) {
            continue;
        }
        renderer.showResult(false);
        if (!renderer.askToPlayAgain()) {
            return 0;
        }
    }
}
