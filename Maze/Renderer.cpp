#include "Renderer.hpp"

#ifdef _WIN32
#include <windows.h>
#else
#include <iostream>
#endif

#include <algorithm>
#include <chrono>
#include <iostream>
#include <memory>
#include <string_view>
#include <thread>

namespace maze {
namespace {

enum class Color {
    Default,
    Green,
    Yellow,
    Red,
    Blue,
    White,
    Magenta,
    Cyan
};

void setColor(Color color) {
#ifdef _WIN32
    constexpr WORD defaultColor = FOREGROUND_RED | FOREGROUND_GREEN | FOREGROUND_BLUE;
    WORD value = defaultColor;
    switch (color) {
    case Color::Green: value = FOREGROUND_GREEN | FOREGROUND_INTENSITY; break;
    case Color::Yellow: value = FOREGROUND_RED | FOREGROUND_GREEN | FOREGROUND_INTENSITY; break;
    case Color::Red: value = FOREGROUND_RED | FOREGROUND_INTENSITY; break;
    case Color::Blue: value = FOREGROUND_BLUE | FOREGROUND_INTENSITY; break;
    case Color::White: value = defaultColor | FOREGROUND_INTENSITY; break;
    case Color::Magenta: value = FOREGROUND_RED | FOREGROUND_BLUE | FOREGROUND_INTENSITY; break;
    case Color::Cyan: value = FOREGROUND_GREEN | FOREGROUND_BLUE | FOREGROUND_INTENSITY; break;
    case Color::Default: break;
    }
    SetConsoleTextAttribute(GetStdHandle(STD_OUTPUT_HANDLE), value);
#else
    constexpr std::string_view reset = "\033[0m";
    std::cout << reset;
    switch (color) {
    case Color::Green: std::cout << "\033[32m"; break;
    case Color::Yellow: std::cout << "\033[33m"; break;
    case Color::Red: std::cout << "\033[31m"; break;
    case Color::Blue: std::cout << "\033[34m"; break;
    case Color::White: std::cout << "\033[37m"; break;
    case Color::Magenta: std::cout << "\033[35m"; break;
    case Color::Cyan: std::cout << "\033[36m"; break;
    case Color::Default: break;
    }
#endif
}

} // namespace

class Renderer::Impl {
public:
    Impl() {
#ifdef _WIN32
        handle_ = GetStdHandle(STD_OUTPUT_HANDLE);
        GetConsoleCursorInfo(handle_, &originalCursor_);
        CONSOLE_SCREEN_BUFFER_INFO screenInfo{};
        if (GetConsoleScreenBufferInfo(handle_, &screenInfo)) {
            originalAttributes_ = screenInfo.wAttributes;
        }
        auto hiddenCursor = originalCursor_;
        hiddenCursor.bVisible = FALSE;
        SetConsoleCursorInfo(handle_, &hiddenCursor);
        SetConsoleTitleW(L"Maze");
#else
        std::cout << "\033[?25l";
#endif
    }

    ~Impl() {
        setColor(Color::Default);
#ifdef _WIN32
        SetConsoleTextAttribute(handle_, originalAttributes_);
        SetConsoleCursorInfo(handle_, &originalCursor_);
#else
        std::cout << "\033[?25h" << std::flush;
#endif
    }

    void clear() const {
#ifdef _WIN32
        COORD origin{0, 0};
        SetConsoleCursorPosition(handle_, origin);
#else
        std::cout << "\033[H\033[2J";
#endif
    }

private:
#ifdef _WIN32
    HANDLE handle_{};
    CONSOLE_CURSOR_INFO originalCursor_{};
    WORD originalAttributes_{};
#endif
};

Renderer::Renderer() : implementation_(std::make_unique<Impl>()) {}
Renderer::~Renderer() = default;

void Renderer::render(const Maze& maze, const Player& player,
                      const std::vector<Enemy>& enemies, int level, std::uint32_t seed,
                      GenerationAlgorithm algorithm, Difficulty difficulty) const {
    implementation_->clear();
    std::cout << "LEVEL " << level << "  SEED " << seed << "  "
              << algorithmName(algorithm) << "  " << difficultyName(difficulty) << '\n';
    for (int y = 0; y < maze.height(); ++y) {
        for (int x = 0; x < maze.width(); ++x) {
            const Position position{x, y};
            const auto enemy = std::find_if(
                enemies.begin(), enemies.end(),
                [position](const Enemy& candidate) { return candidate.position() == position; });
            if (player.position() == position) {
                setColor(Color::Blue);
#ifdef _WIN32
                std::cout << static_cast<char>(2);
#else
                std::cout << "♂";
#endif
            } else if (enemy != enemies.end()) {
                setColor(Color::Red);
#ifdef _WIN32
                std::cout << static_cast<char>(1);
#else
                std::cout << "☻";
#endif
            } else {
                switch (maze.cellAt(position)) {
                case CellType::Floor: setColor(Color::Default); std::cout << ' '; break;
                case CellType::Wall:
                    setColor(Color::Green);
#ifdef _WIN32
                    std::cout << static_cast<char>(178);
#else
                    std::cout << "█";
#endif
                    break;
                case CellType::Border:
                    setColor(Color::White);
#ifdef _WIN32
                    std::cout << static_cast<char>(178);
#else
                    std::cout << "█";
#endif
                    break;
                case CellType::Coin:
                    setColor(Color::Yellow);
                    std::cout << '.';
                    break;
                case CellType::Treasure:
                    setColor(Color::Magenta);
                    std::cout << '$';
                    break;
                case CellType::Bonus:
                    setColor(Color::Cyan);
                    std::cout << '+';
                    break;
                case CellType::SecretRoom:
                    setColor(Color::Magenta);
                    std::cout << '?';
                    break;
                }
            }
        }
        setColor(Color::Default);
        if (y == 0) {
            std::cout << "   COINS: " << player.coins() << "   HEALTH: " << player.health();
            std::cout << std::string(40, ' ');
        }
        std::cout << '\n';
    }
    std::cout << "Arrows: move  Enter/Esc/Space/Q: menu  . coin  $ treasure  + health  ? secret"
              << std::flush;
}

void Renderer::showLevelComplete(int nextLevel) const {
    std::cout << "\nLevel complete! Preparing level " << nextLevel << "...\n" << std::flush;
    std::this_thread::sleep_for(std::chrono::milliseconds(1200));
}

void Renderer::showResult(bool won) const {
#ifdef _WIN32
    MessageBoxA(nullptr, won ? "You found the exit!" : "Health is over!",
                won ? "WIN!" : "FAIL!", MB_OK);
#else
    std::cout << (won ? "\nYou found the exit!\n" : "\nHealth is over!\n");
#endif
}

bool Renderer::askToPlayAgain() const {
#ifdef _WIN32
    return MessageBoxA(nullptr, "Want to play again?", "Maze", MB_YESNO) == IDYES;
#else
    std::cout << "Return to main menu? [y/N] " << std::flush;
    std::string answer;
    std::getline(std::cin, answer);
    return answer == "y" || answer == "Y";
#endif
}

} // namespace maze
