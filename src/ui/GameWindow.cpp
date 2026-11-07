#include "ui/GameWindow.h"

#include "raylib.h"

namespace game::ui {

GameWindow::GameWindow() {
    InitWindow(800, 600, "FAST Defense");
    SetTargetFPS(60);
}

GameWindow::~GameWindow() {
    CloseWindow();
}

void GameWindow::run() {
    while (!WindowShouldClose()) {
        const float deltaTime = GetFrameTime();
        gameState_.update(deltaTime);

        BeginDrawing();
        ClearBackground(RAYWHITE);
        gameState_.render();
        EndDrawing();
    }
}

} // namespace game::ui

