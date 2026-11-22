#include "ui/GameWindow.h"

#include "ui/Viewport.h"

namespace game::ui {

GameWindow::GameWindow() {
    SetConfigFlags(FLAG_MSAA_4X_HINT);
    InitWindow(1280, 720, "FAST Defense");
    SetTargetFPS(60);
    SetExitKey(KEY_NULL);

    viewportTarget_ = LoadRenderTexture(Viewport::kWidth, Viewport::kHeight);
    if (viewportTarget_.id != 0) {
        SetTextureFilter(viewportTarget_.texture, TEXTURE_FILTER_BILINEAR);
    }

    gameState_.init();
}

GameWindow::~GameWindow() {
    gameState_.shutdown();
    if (viewportTarget_.id != 0) {
        UnloadRenderTexture(viewportTarget_);
        viewportTarget_ = {};
    }
    CloseWindow();
}

void GameWindow::run() {
    while (!WindowShouldClose() && !gameState_.shouldClose()) {
        if (IsKeyPressed(KEY_F11)) {
            ToggleBorderlessWindowed();
        }

        const float deltaTime = GetFrameTime();
        const Vector2 virtualMouse = Viewport::screenToVirtual(GetMousePosition());
        gameState_.update(deltaTime, virtualMouse);

        BeginTextureMode(viewportTarget_);
        ClearBackground(BLACK);
        gameState_.render();
        EndTextureMode();

        BeginDrawing();
        ClearBackground(BLACK);
        const Rectangle src{0.0f, 0.0f, Viewport::kWidthF, -Viewport::kHeightF};
        DrawTexturePro(viewportTarget_.texture, src, Viewport::destinationRect(), {0.0f, 0.0f}, 0.0f, WHITE);
        EndDrawing();
    }
}

} // namespace game::ui
