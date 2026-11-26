#pragma once

#include "raylib.h"

namespace game::ui {

enum class MainMenuAction {
    None,
    Start,
    About,
    Quit
};

class MainMenu {
public:
    MainMenu() = default;
    ~MainMenu();

    void load();
    void unload();

    MainMenuAction update(float deltaTime, Vector2 virtualMouse);
    void render() const;
    void renderAbout() const;

private:
    static Texture2D loadMenuTexture(const char* filename);
    static Font loadGameFont(const char* filename, int fontSize);

    Texture2D background_{};
    Texture2D aboutBackground_{};
    Texture2D startNormal_{};
    Texture2D startHover_{};
    Texture2D aboutNormal_{};
    Texture2D aboutHover_{};
    Texture2D quitButton_{};
    Font pixelFont_{};

    bool loaded_{false};
    bool hasCustomFont_{false};
    bool startHovered_{false};
    bool aboutHovered_{false};
    bool quitHovered_{false};
    float quitScale_{1.0f};
};

} // namespace game::ui
