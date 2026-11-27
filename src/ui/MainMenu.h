#pragma once

#include "raylib.h"

namespace game::ui {

/**
 * @brief Actions triggered by user interaction on the Main Menu screen.
 */
enum class MainMenuAction {
    None,
    Start,
    About,
    Quit
};

/**
 * @brief Renders and updates the native 1080p Main Menu and About credits screen.
 */
class MainMenu {
public:
    MainMenu() = default;

    /**
     * @brief Releases any loaded menu textures and fonts on destruction.
     */
    ~MainMenu();

    /**
     * @brief Loads menu backgrounds, button state sprites, and the pixel font.
     */
    void load();

    /**
     * @brief Unloads all menu textures and custom fonts and resets the mouse cursor.
     */
    void unload();

    /**
     * @brief Evaluates button hover animations, clicks, and ESC exit in 1920x1080 space.
     * @param deltaTime Frame delta time in seconds.
     * @param virtualMouse Cursor position in 1920x1080 virtual coordinates.
     * @return Triggered menu action for this frame, or MainMenuAction::None.
     */
    MainMenuAction update(float deltaTime, Vector2 virtualMouse);

    /**
     * @brief Evaluates hover feedback, clickable URL pills, and ESC return on the About screen.
     * @param virtualMouse Cursor position in 1920x1080 virtual coordinates.
     * @return true if the player pressed ESC to return to the Main Menu.
     */
    bool updateAbout(Vector2 virtualMouse);

    /**
     * @brief Draws the Main Menu background and interactive START, ABOUT, and QUIT layers.
     */
    void render() const;

    /**
     * @brief Draws the About parchment background with pixel-font team credits.
     */
    void renderAbout() const;

    /**
     * @brief Returns true once whenever the mouse newly enters a menu or About interactive button.
     */
    bool consumeHoverSoundTrigger();

private:
    /**
     * @brief Loads a texture from assets/ui/menu/ with bilinear filtering enabled.
     * @param filename Texture filename inside the menu assets folder.
     * @return Loaded Texture2D (id == 0 if missing).
     */
    static Texture2D loadMenuTexture(const char* filename);

    /**
     * @brief Loads a custom font from assets/fonts/ at the requested rasterization size.
     * @param filename Font filename inside the fonts assets folder.
     * @param fontSize Base glyph rasterization height in pixels.
     * @return Loaded Font (falls back to default raylib font if missing).
     */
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
    int hoveredAboutLink_{-1};
    bool hoverSoundTriggered_{false};
};

} // namespace game::ui
