#pragma once

#include "logic/entities/Enemy.h"
#include "logic/entities/Tower.h"
#include "raylib.h"

namespace game::ui {

/**
 * @brief Four-frame animation sprite bundle for an enemy archetype.
 */
struct EnemySpriteSet {
    Texture2D idle{};
    Texture2D run1{};
    Texture2D run2{};
    Texture2D attack{};
};

/**
 * @brief Centralized owner of gameplay textures (towers, enemy animations, HUD icons, font).
 */
class GameAssets {
public:
    GameAssets() = default;
    ~GameAssets();

    GameAssets(const GameAssets&) = delete;
    GameAssets& operator=(const GameAssets&) = delete;

    /**
     * @brief Loads only the pixel font immediately so Frame 1 of the loading screen renders crisply.
     */
    void loadFontOnly();

    /**
     * @brief Loads the 4 defensive tower sprites and HUD pause icon.
     */
    void loadTowersAndHud();

    /**
     * @brief Loads all 3 four-frame animated enemy sprite sets and marks assets ready.
     */
    void loadEnemySprites();

    /**
     * @brief Convenience loader executing all asset stages synchronously.
     */
    void load();

    /**
     * @brief Unloads all loaded textures and fonts safely.
     */
    void unload();

    /**
     * @brief Returns the sprite texture for a tower archetype.
     * @param type Tower archetype identifier.
     * @return Const reference to the loaded Texture2D.
     */
    const Texture2D& getTowerTexture(game::entities::TowerType type) const;

    /**
     * @brief Returns the 4-frame animation sprite set for an enemy archetype.
     * @param type Enemy archetype identifier.
     * @return Const reference to the EnemySpriteSet.
     */
    const EnemySpriteSet& getEnemySprites(game::entities::EnemyType type) const;

    const Texture2D& getPauseIcon() const { return pauseButton_; }
    const Font& getPixelFont() const { return pixelFont_; }
    bool isLoaded() const { return loaded_; }

private:
    static Texture2D loadSpriteTexture(const char* relativePath);

    Texture2D towerNormal_{};
    Texture2D towerIce_{};
    Texture2D towerTesla_{};
    Texture2D towerArtillery_{};

    EnemySpriteSet normalEnemy_{};
    EnemySpriteSet striderEnemy_{};
    EnemySpriteSet juggernautEnemy_{};

    Texture2D pauseButton_{};
    Font pixelFont_{};
    bool loaded_{false};
    bool hasCustomFont_{false};
};

} // namespace game::ui
