#pragma once

#include "logic/GameStageState.h"
#include "logic/entities/Tower.h"
#include "logic/systems/PowerGrid.h"
#include "ui/GameAssets.h"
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
    ToggleMute,
    SetTowerPrioritySmart,
    SetTowerPriorityClosest,
    SetTowerPriorityFurthest,
    SetTowerPriorityHighestHp,
    CloseTowerInspector,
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
    float waveThreatMultiplier{1.0f};
    unsigned int stage1WavesSurvived{0};
    unsigned int stage2WavesSurvived{0};
    float intermissionSecondsRemaining{0.0f};
    game::entities::TowerType selectedTower{game::entities::TowerType::Normal};
    bool canUndo{false};
    bool paused{false};
    bool muted{false};
    bool showInsufficientGold{false};
    Vector2 hoveredPadPos{0.0f, 0.0f};
    bool hoveredPadIsSpecial{false};
    int hoveredPadBonusCost{0};
    game::systems::WireCostPreview hoveredPadPreview{};

    bool hasSelectedTower{false};
    Vector2 selectedTowerPos{0.0f, 0.0f};
    const char* selectedTowerName{nullptr};
    bool selectedTowerIsSpecial{false};
    game::entities::TargetPriority selectedTowerPriority{game::entities::TargetPriority::SmartRisk};
};

/**
 * @brief Renders and processes input for the compact 1920x1080 HUD with predictive proximity opacity.
 */
class Hud {
public:
    Hud() = default;
    ~Hud() = default;

    /**
     * @brief Processes HUD button clicks, hotkeys, and smart predictive hover opacity in 1920x1080 space.
     * @param deltaTime Frame delta time in seconds.
     * @param virtualMouse Cursor position in 1920x1080 space.
     * @param state Current gameplay snapshot.
     * @return Triggered HudAction or HudAction::None.
     */
    HudAction update(float deltaTime, Vector2 virtualMouse, const HudViewState& state);

    /**
     * @brief Draws the sleek HUD panels, tower selector bar with sprites, Undo/Skip/Mute/Pause, and tooltips.
     * @param state Current gameplay snapshot.
     * @param assets Loaded UI & tower sprites + pixel font.
     */
    void render(const HudViewState& state, const GameAssets& assets) const;

    /**
     * @brief Returns true once when the cursor newly enters an interactive HUD button (for menu hover SFX).
     */
    bool consumeHoverSoundTrigger();

    /**
     * @brief Returns true if @p virtualMouse lies over an interactive HUD bar so map clicks don't fire behind UI.
     */
    bool isMouseOverHud(Vector2 virtualMouse, const HudViewState& state) const;

private:
    int hoveredButtonIndex_{-1};
    int prevHoveredButtonIndex_{-1};
    bool hoverSoundTriggered_{false};

    bool hasPrevMouse_{false};
    Vector2 prevMouse_{0.0f, 0.0f};
    float topAlpha_{0.75f};
    float bottomAlpha_{0.75f};
    float topRightAlpha_{0.75f};
    float bottomWakeTimer_{0.0f};
    float topWakeTimer_{0.0f};
    float topRightWakeTimer_{0.0f};
};

} // namespace game::ui
