#include "ui/GameWindow.h"

#include "raylib.h"

namespace game::ui {

GameWindow::GameWindow() {
    SetConfigFlags(FLAG_MSAA_4X_HINT);
    InitWindow(1280, 720, "FAST Defense");
    SetTargetFPS(60);
    SetExitKey(KEY_NULL);
    gameState_.init();
}

GameWindow::~GameWindow() {
    gameState_.shutdown();
    CloseWindow();
}

void GameWindow::run() {
    while (!WindowShouldClose() && !gameState_.shouldClose()) {
        const float deltaTime = GetFrameTime();
        gameState_.update(deltaTime);

        BeginDrawing();
        ClearBackground(RAYWHITE);
        gameState_.render();
        EndDrawing();
    }
}

} // namespace game::ui
