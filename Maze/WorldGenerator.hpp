#pragma once

#include "GameConfig.hpp"
#include "Maze.hpp"

#include <memory>
#include <random>
#include <vector>

namespace maze {

class GenerationStrategy {
public:
    virtual ~GenerationStrategy() = default;
    [[nodiscard]] virtual GenerationAlgorithm algorithm() const noexcept = 0;
    virtual void generate(int width, int height, std::vector<CellType>& cells,
                          std::mt19937& random, Difficulty difficulty) const = 0;
};

[[nodiscard]] std::unique_ptr<GenerationStrategy> makeGenerationStrategy(
    GenerationAlgorithm algorithm);

} // namespace maze
