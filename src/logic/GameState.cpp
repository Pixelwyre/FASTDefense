#include "logic/GameState.h"

#include "ui/Viewport.h"
#include "raylib.h"

namespace game::logic {

GameState::GameState() = default;

void GameState::init() {
    mainMenu_.load();
}

void GameState::shutdown() {
    mainMenu_.unload();
}

void GameState::update(float deltaTime, Vector2 virtualMouse) {
    elapsedTime_ += deltaTime;

    switch (currentScreen_) {
    case Screen::MainMenu: {
        const game::ui::MainMenuAction action = mainMenu_.update(deltaTime, virtualMouse);
        if (action == game::ui::MainMenuAction::Start) {
            currentScreen_ = Screen::Playing;
        } else if (action == game::ui::MainMenuAction::About) {
            currentScreen_ = Screen::About;
        } else if (action == game::ui::MainMenuAction::Quit) {
            running_ = false;
        }
        break;
    }
    case Screen::About: {
        if (mainMenu_.updateAbout(virtualMouse)) {
            currentScreen_ = Screen::MainMenu;
        }
        break;
    }
    case Screen::Playing: {
        if (IsKeyPressed(KEY_ESCAPE)) {
            currentScreen_ = Screen::MainMenu;
        }
        break;
    }
    }
}

void GameState::render() const {
    switch (currentScreen_) {
    case Screen::MainMenu: {
        mainMenu_.render();
        break;
    }
    case Screen::About: {
        mainMenu_.renderAbout();
        break;
    }
    case Screen::Playing: {
        ClearBackground({20, 26, 36, 255});
        const char* msg = "Game Started - Press ESC to return to Main Menu";
        const int fontSize = 42;
        const int textW = MeasureText(msg, fontSize);
        DrawText(
            msg,
            (game::ui::Viewport::kWidth - textW) / 2,
            (game::ui::Viewport::kHeight - fontSize) / 2,
            fontSize,
            RAYWHITE
        );
        break;
    }
    }
}

bool GameState::shouldClose() const {
    return !running_;
}

} // namespace game::logic
