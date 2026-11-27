#pragma once

#include "logic/GameStageState.h"
#include "logic/entities/Tower.h"
#include "logic/systems/PowerGrid.h"
#include "raylib.h"

namespace game::ui {

/**
 * @brief Interactive actions emitted by the in-game HUD overlay.
 */
enum class HudAction {
    None,
    SelectNormalTower,
    SelectIceTower,
    SelectTeslaTower,
    SelectArtilleryTower,
    UndoPlacement,
    SkipIntermission,
    TogglePause,
    RestartGame,
    ReturnToMenu
};

/**
 * @brief Read-only snapshot passed to Hud::render() for displaying current gameplay state.
 */
struct HudViewState {
    game::logic::GameplayPhase phase{game::logic::GameplayPhase::Stage1Gate};
    int gold{0};
    int lives{0};
    unsigned int currentWave{0};
    unsigned int totalWaves{0};
    float intermissionSecondsRemaining{0.0f};
    game::entities::TowerType selectedTower{game::entities::TowerType::Normal};
    bool canUndo{false};
    bool paused{false};
    bool showInsufficientGold{false};
    Vector2 hoveredPadPos{0.0f, 0.0f};
    game::systems::WireCostPreview hoveredPadPreview{};
};

/**
 * @brief Renders and processes input for the 1920x1080 in-game HUD (Gold, Lives, Waves, Tower Bar, Undo, Pause).
 */
class Hud {
public:
    Hud() = default;
    ~Hud() = default;

    /**
     * @brief Processes HUD button clicks and hotkeys inside 1920x1080 virtual coordinates.
     * @param virtualMouse Cursor position in 1920x1080 space.
     * @param state Current gameplay snapshot.
     * @return Triggered HudAction or HudAction::None.
     */
    HudAction update(Vector2 virtualMouse, const HudViewState& state);

    /**
     * @brief Draws the HUD panels, tower selector bar, Undo/Skip/Pause buttons, and hovered wire-cost tooltip.
     * @param state Current gameplay snapshot.
     * @param pauseIcon Texture for the top-right pause button (assets/ui/hud/btn_pause.png).
     * @param font Pixel font used for HUD counters and labels.
     */
    void render(const HudViewState& state, const Texture2D& pauseIcon, const Font& font) const;

    /**
     * @brief Returns true if @p virtualMouse lies over an interactive HUD bar so map clicks don't fire behind UI.
     */
    bool isMouseOverHud(Vector2 virtualMouse, const HudViewState& state) const;

private:
    int hoveredButtonIndex_{-1};
};

} // namespace game::ui
