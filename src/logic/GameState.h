#pragma once

#include "audio/AudioManager.h"
#include "logic/GameStageState.h"
#include "logic/dsa/structures/DoublyLinkedList.h"
#include "logic/entities/Enemy.h"
#include "logic/entities/Projectile.h"
#include "logic/entities/Tower.h"
#include "logic/systems/GridMap.h"
#include "logic/systems/PowerGrid.h"
#include "logic/systems/UndoManager.h"
#include "logic/systems/WaveManager.h"
#include "ui/GameAssets.h"
#include "ui/Hud.h"
#include "ui/MainMenu.h"

namespace game::logic {

/**
 * @brief Transient visual effect (AoE mortar blast ring or floating gold reward text).
 */
struct VisualEffect {
    Vector2 position{0.0f, 0.0f};
    float radius{40.0f};
    float timer{0.35f};
    float maxDuration{0.35f};
    Color color{255, 165, 50, 255};
    int goldAmount{0};
    int lifeLost{0};
};

/**
 * @brief Top-level game state coordinator managing FSM transitions, simulation updates, and rendering.
 */
class GameState {
public:
    GameState();
    ~GameState() = default;

    /**
     * @brief Loads menu and gameplay assets after raylib window initialization.
     */
    void init();

    /**
     * @brief Releases all dynamic entities, stage textures, and loaded assets before window teardown.
     */
    void shutdown();

    /**
     * @brief Advances active FSM phase logic and processes input in 1920x1080 coordinates.
     * @param deltaTime Frame delta time in seconds.
     * @param virtualMouse Cursor position mapped into 1920x1080 virtual viewport coordinates.
     */
    void update(float deltaTime, Vector2 virtualMouse);

    /**
     * @brief Renders the active screen or gameplay stage into the 1920x1080 render target.
     */
    void render() const;

    /**
     * @brief Indicates whether the game loop should terminate.
     * @return true once a quit action has been triggered, false otherwise.
     */
    bool shouldClose() const;

private:
    void startCampaign();
    void transitionToIntermissionStage2();
    void beginStage2Waves();
    void cleanupActiveStageEntities();

    void handleGameplayHudAction(game::ui::HudAction action);
    void tryPlaceTowerAtPad(int padId);
    void rebuildSlowZonesAndReroute();
    void updateTowersAndCombat(float deltaTime);
    void updateProjectiles(float deltaTime);
    void updateEnemies(float deltaTime);
    void updateVisualEffects(float deltaTime);
    void renderLoadingScreen() const;
    game::ui::HudViewState buildHudViewState() const;

    bool running_{true};
    bool paused_{false};
    float elapsedTime_{0.0f};
    GameplayPhase phase_{GameplayPhase::Loading};

    int loadingStep_{0};
    int loadingFrameDelay_{2};
    float loadingTarget_{0.08f};
    float displayProgress_{0.04f};
    float loadingHoldTimer_{0.0f};
    const char* loadingStatus_{"Loading menu interface & campus art..."};

    game::ui::MainMenu mainMenu_;
    game::ui::GameAssets assets_;
    game::ui::Hud hud_;
    game::audio::AudioManager audio_;

    game::systems::GridMap gridMap_;
    game::systems::PowerGrid powerGrid_;
    game::systems::WaveManager waveManager_;
    game::systems::UndoManager undoManager_;

    dsa::DoublyLinkedList<game::entities::Enemy*> activeEnemies_;
    dsa::DoublyLinkedList<game::entities::Projectile*> activeProjectiles_;
    dsa::DoublyLinkedList<VisualEffect> visualEffects_;

    int playerGold_{340};
    int playerLives_{20};
    unsigned int stage1WavesSurvived_{0};
    unsigned int stage2WavesSurvived_{0};
    unsigned int lastObservedWave_{0};
    float intermissionTimer_{90.0f};
    float insufficientGoldTimer_{0.0f};
    float gateDamageFlashTimer_{0.0f};
    int hoveredPadId_{-1};
    int selectedTowerPadId_{-1};
    game::entities::TowerType selectedTowerType_{game::entities::TowerType::Normal};
};

} // namespace game::logic
