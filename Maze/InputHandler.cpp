#include "InputHandler.hpp"

#ifdef _WIN32
#include <conio.h>
#else
#include <poll.h>
#include <termios.h>
#include <unistd.h>

#endif

namespace maze {

class InputHandler::Impl {
public:
#ifndef _WIN32
    Impl() {
        if (isatty(STDIN_FILENO) && tcgetattr(STDIN_FILENO, &original_) == 0) {
            auto raw = original_;
            raw.c_lflag &= static_cast<tcflag_t>(~(ICANON | ECHO));
            raw.c_cc[VMIN] = 0;
            raw.c_cc[VTIME] = 0;
            terminalConfigured_ = tcsetattr(STDIN_FILENO, TCSANOW, &raw) == 0;
        }
    }

    ~Impl() {
        if (terminalConfigured_) {
            tcsetattr(STDIN_FILENO, TCSANOW, &original_);
        }
    }

    std::optional<InputAction> readAction() const {
        unsigned char key{};
        if (!readByte(key, 0)) {
            return std::nullopt;
        }
        if (key == 27) {
            unsigned char bracket{};
            unsigned char arrow{};
            if (!readByte(bracket, 20) || bracket != '[' || !readByte(arrow, 20)) {
                return InputAction::Quit;
            }
            switch (arrow) {
            case 'A': return InputAction::Up;
            case 'B': return InputAction::Down;
            case 'C': return InputAction::Right;
            case 'D': return InputAction::Left;
            default: return std::nullopt;
            }
        }
        if (key == 'q' || key == 'Q' || key == '\r' || key == '\n' || key == ' ') {
            return InputAction::Quit;
        }
        return std::nullopt;
    }

private:
    static bool readByte(unsigned char& byte, int timeoutMilliseconds) {
        pollfd descriptor{STDIN_FILENO, POLLIN, 0};
        if (::poll(&descriptor, 1, timeoutMilliseconds) <= 0 ||
            (descriptor.revents & POLLIN) == 0) {
            return false;
        }
        return read(STDIN_FILENO, &byte, 1) == 1;
    }

    termios original_{};
    bool terminalConfigured_{};
#endif
};

InputHandler::InputHandler() : implementation_(std::make_unique<Impl>()) {}
InputHandler::~InputHandler() = default;

std::optional<InputAction> InputHandler::poll() {
#ifdef _WIN32
    if (!_kbhit()) {
        return std::nullopt;
    }
    const int key = _getch();
    if (key == 0 || key == 224) {
        switch (_getch()) {
        case 72: return InputAction::Up;
        case 80: return InputAction::Down;
        case 75: return InputAction::Left;
        case 77: return InputAction::Right;
        default: return std::nullopt;
        }
    }
    if (key == 27 || key == 13 || key == 32) {
        return InputAction::Quit;
    }
    return std::nullopt;
#else
    return implementation_->readAction();
#endif
}

} // namespace maze
