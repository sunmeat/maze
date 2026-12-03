#pragma once

#include "Position.hpp"

#include <memory>
#include <optional>

namespace maze {

enum class InputAction {
    Up,
    Down,
    Left,
    Right,
    Quit
};

class InputHandler {
public:
    InputHandler();
    ~InputHandler();

    InputHandler(const InputHandler&) = delete;
    InputHandler& operator=(const InputHandler&) = delete;

    [[nodiscard]] std::optional<InputAction> poll();

private:
    class Impl;
    std::unique_ptr<Impl> implementation_;
};

} // namespace maze
