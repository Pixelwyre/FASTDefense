#pragma once

#include "ui/MainMenu.h"

namespace game::logic {

class GameState {
public:
    enum class Screen {
        MainMenu,
        Playing,
        About
    };

    GameState();
    ~GameState() = default;

    void init();
    void shutdown();

    void update(float deltaTime, Vector2 virtualMouse);
    void render() const;
    bool shouldClose() const;

private:
    bool running_{true};
    float elapsedTime_{0.0f};
    Screen currentScreen_{Screen::MainMenu};
    game::ui::MainMenu mainMenu_;
};

} // namespace game::logic
