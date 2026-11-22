#pragma once

#include "logic/GameState.h"
#include "raylib.h"

namespace game::ui {

class GameWindow {
public:
    GameWindow();
    ~GameWindow();

    void run();

private:
    RenderTexture2D viewportTarget_{};
    game::logic::GameState gameState_;
};

} // namespace game::ui
