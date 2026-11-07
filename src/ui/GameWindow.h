#pragma once

#include "logic/GameState.h"

namespace game::ui {

class GameWindow {
public:
    GameWindow();
    ~GameWindow();

    void run();

private:
    game::logic::GameState gameState_;
};

} // namespace game::ui

