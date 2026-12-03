#include "MainMenu.hpp"

#include <array>
#include <charconv>
#include <iostream>
#include <limits>
#include <string>
#include <string_view>

namespace maze {
namespace {

template <typename Integer>
[[nodiscard]] bool parseInteger(std::string_view text, Integer& value) {
    if (text.empty()) return false;
    const auto [end, error] = std::from_chars(text.data(), text.data() + text.size(), value);
    return error == std::errc{} && end == text.data() + text.size();
}

[[nodiscard]] bool readNumber(std::istream& input, std::ostream& output,
                              std::string_view prompt, int minimum, int maximum,
                              int defaultValue, int& result) {
    while (true) {
        output << prompt << " [" << defaultValue << "]: " << std::flush;
        std::string line;
        if (!std::getline(input, line)) return false;
        if (line.empty()) {
            result = defaultValue;
            return true;
        }
        int value{};
        if (parseInteger(line, value) && value >= minimum && value <= maximum) {
            result = value;
            return true;
        }
        output << "Enter a number from " << minimum << " to " << maximum << ".\n";
    }
}

} // namespace

std::optional<WorldSettings> MainMenu::configure(
    std::istream& input, std::ostream& output, std::uint32_t randomSeed) const {
    constexpr std::array algorithms{
        GenerationAlgorithm::RecursiveBacktracking,
        GenerationAlgorithm::RandomizedPrim,
        GenerationAlgorithm::RandomizedKruskal,
        GenerationAlgorithm::Wilson,
        GenerationAlgorithm::CellularAutomata
    };

    output << "\n=== MAZE: NEW WORLD ===\n";
    for (std::size_t i = 0; i < algorithms.size(); ++i) {
        output << (i + 1) << ". " << algorithmName(algorithms[i]) << '\n';
    }
    output << "0. Exit\n";

    int selection{};
    if (!readNumber(input, output, "Generation algorithm (0-5)", 0, 5, 1, selection) ||
        selection == 0) {
        return std::nullopt;
    }

    WorldSettings settings;
    settings.algorithm = algorithms[static_cast<std::size_t>(selection - 1)];
    if (!readNumber(input, output, "World width (11-81)", 11, 81, settings.width,
                    settings.width) ||
        !readNumber(input, output, "World height (9-41)", 9, 41, settings.height,
                    settings.height)) {
        return std::nullopt;
    }

    output << "Difficulty: 1. Easy  2. Normal  3. Hard\n";
    int difficulty{};
    if (!readNumber(input, output, "Select difficulty (1-3)", 1, 3, 2, difficulty)) {
        return std::nullopt;
    }
    settings.difficulty = static_cast<Difficulty>(difficulty - 1);

    output << "World seed (blank for random seed " << randomSeed << "): " << std::flush;
    std::string line;
    if (!std::getline(input, line)) return std::nullopt;
    if (line.empty()) {
        settings.seed = randomSeed;
        return settings;
    }
    if (!parseInteger(line, settings.seed)) {
        output << "Invalid seed; using random seed " << randomSeed << ".\n";
        settings.seed = randomSeed;
    }
    return settings;
}

} // namespace maze
