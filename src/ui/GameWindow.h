#pragma once

#include "logic/GameState.h"
#include "raylib.h"

namespace game::ui {

/**
 * @brief Owns the raylib window, off-screen 1080p render target, and main 60 FPS loop.
 */
class GameWindow {
public:
    /**
     * @brief Initializes the window, F11/ESC input behavior, 1080p viewport target, and game state.
     */
    GameWindow();

    /**
     * @brief Shuts down game state, frees the viewport render texture, and closes the window.
     */
    ~GameWindow();

    /**
     * @brief Runs the main update-render loop until the window closes or GameState requests exit.
     */
    void run();

private:
    RenderTexture2D viewportTarget_{};
    game::logic::GameState gameState_;
};

} // namespace game::ui
