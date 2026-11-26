#pragma once

#include "ui/MainMenu.h"

namespace game::logic {

/**
 * @brief Top-level game state coordinator managing screen transitions, updates, and rendering.
 */
class GameState {
public:
    /**
     * @brief Active high-level UI/gameplay screens.
     */
    enum class Screen {
        MainMenu,
        Playing,
        About
    };

    /**
     * @brief Constructs the initial game state starting on the main menu.
     */
    GameState();
    ~GameState() = default;

    /**
     * @brief Loads menu assets and prepares runtime state after window initialization.
     */
    void init();

    /**
     * @brief Releases loaded textures and fonts before window teardown.
     */
    void shutdown();

    /**
     * @brief Advances active screen logic and handles input for the current frame.
     * @param deltaTime Frame delta time in seconds.
     * @param virtualMouse Cursor position mapped into 1920x1080 virtual viewport coordinates.
     */
    void update(float deltaTime, Vector2 virtualMouse);

    /**
     * @brief Renders the active screen into the current 1920x1080 render target.
     */
    void render() const;

    /**
     * @brief Indicates whether the game loop should terminate.
     * @return true once a quit action has been triggered, false otherwise.
     */
    bool shouldClose() const;

private:
    bool running_{true};
    float elapsedTime_{0.0f};
    Screen currentScreen_{Screen::MainMenu};
    game::ui::MainMenu mainMenu_;
};

} // namespace game::logic
