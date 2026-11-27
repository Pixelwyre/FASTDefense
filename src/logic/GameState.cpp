#include "logic/GameState.h"

#include "logic/dsa/algorithms/Algos.h"
#include "logic/dsa/structures/DynamicSafeArray.h"
#include "ui/Viewport.h"

#include <algorithm>
#include <cmath>
#include <cstdio>

namespace game::logic {
namespace {

struct RenderableEntity {
    float sortY{0.0f};
    const game::entities::Entity* entity{nullptr};
};

float distSquared(Vector2 a, Vector2 b) {
    const float dx = b.x - a.x;
    const float dy = b.y - a.y;
    return dx * dx + dy * dy;
}

} // namespace

GameState::GameState() = default;

void GameState::init() {
    mainMenu_.load();
    assets_.load();
}

void GameState::shutdown() {
    cleanupActiveStageEntities();
    gridMap_.unload();
    powerGrid_.clear();
    waveManager_.clear();
    undoManager_.clear();
    assets_.unload();
    mainMenu_.unload();
}

void GameState::cleanupActiveStageEntities() {
    for (auto* node = activeEnemies_.getHead(); node != nullptr; node = node->next) {
        delete node->data;
    }
    activeEnemies_.clear();

    for (auto* node = activeProjectiles_.getHead(); node != nullptr; node = node->next) {
        delete node->data;
    }
    activeProjectiles_.clear();

    visualEffects_.clear();

    const auto& pads = gridMap_.getTowerPads();
    for (unsigned int i = 0; i < pads.getSize(); ++i) {
        auto* pad = gridMap_.getPad(static_cast<int>(i));
        if (pad && pad->tower) {
            delete pad->tower;
            pad->tower = nullptr;
            pad->occupied = false;
        }
    }
}

void GameState::startCampaign() {
    cleanupActiveStageEntities();
    undoManager_.clear();

    playerGold_ = 320;
    playerLives_ = 20;
    paused_ = false;
    insufficientGoldTimer_ = 0.0f;
    hoveredPadId_ = -1;
    selectedTowerType_ = game::entities::TowerType::Normal;

    gridMap_.loadStage(game::systems::StageId::Stage1Gate);
    powerGrid_.init(gridMap_.getGeneratorPosition(), 0.12f);
    waveManager_.loadStageWaves(game::systems::StageId::Stage1Gate);
    phase_ = GameplayPhase::Stage1Gate;
}

void GameState::transitionToIntermissionStage2() {
    cleanupActiveStageEntities();
    undoManager_.clear();

    playerGold_ += 240;
    paused_ = false;
    insufficientGoldTimer_ = 0.0f;
    hoveredPadId_ = -1;
    intermissionTimer_ = 90.0f;

    gridMap_.loadStage(game::systems::StageId::Stage2Campus);
    powerGrid_.init(gridMap_.getGeneratorPosition(), 0.12f);
    waveManager_.clear();
    phase_ = GameplayPhase::IntermissionToStage2;
}

void GameState::beginStage2Waves() {
    waveManager_.loadStageWaves(game::systems::StageId::Stage2Campus);
    phase_ = GameplayPhase::Stage2Campus;
}

void GameState::rebuildSlowZonesAndReroute() {
    gridMap_.resetSlowZones();

    const auto& pads = gridMap_.getTowerPads();
    for (unsigned int i = 0; i < pads.getSize(); ++i) {
        const auto& pad = pads[i];
        if (pad.occupied && pad.tower && pad.tower->getType() == game::entities::TowerType::Ice) {
            gridMap_.applySlowZone(pad.center, pad.tower->getRange(), 5.0f);
        }
    }

    // Recompute paths for active enemies so they dynamically route around Ice Tower slow zones
    for (auto* node = activeEnemies_.getHead(); node != nullptr; node = node->next) {
        game::entities::Enemy* enemy = node->data;
        if (!enemy || !enemy->isActive()) {
            continue;
        }
        const unsigned int currV = enemy->getCurrentWaypointVertex();
        auto path = gridMap_.hasSlowZones()
                        ? gridMap_.computePathDijkstra(currV)
                        : gridMap_.computePathBFS(currV);
        if (!path.empty()) {
            auto waypoints = gridMap_.extractWaypoints(path);
            enemy->setPath(std::move(path), std::move(waypoints));
        }
    }
}

void GameState::tryPlaceTowerAtPad(int padId) {
    game::systems::TowerPad* pad = gridMap_.getPad(padId);
    if (!pad || pad->occupied) {
        return; // Defensive occupied/invalid pad guard
    }

    const int baseCost = game::entities::Tower::getBasePriceForType(selectedTowerType_);
    const auto preview = powerGrid_.previewPlacement(pad->center, baseCost);
    if (!preview.valid || playerGold_ < preview.totalCost) {
        insufficientGoldTimer_ = 1.6f; // Defensive insufficient-gold guard
        return;
    }

    playerGold_ -= preview.totalCost;
    const unsigned int powerNodeId = powerGrid_.addTowerNode(pad->padId, pad->center);

    game::entities::Tower* tower = nullptr;
    switch (selectedTowerType_) {
    case game::entities::TowerType::Normal:
        tower = new game::entities::NormalTower(pad->center, pad->padId, powerNodeId, preview.totalCost);
        break;
    case game::entities::TowerType::Ice:
        tower = new game::entities::IceTower(pad->center, pad->padId, powerNodeId, preview.totalCost);
        break;
    case game::entities::TowerType::Tesla:
        tower = new game::entities::TeslaTower(pad->center, pad->padId, powerNodeId, preview.totalCost);
        break;
    case game::entities::TowerType::Artillery:
        tower = new game::entities::ArtilleryTower(pad->center, pad->padId, powerNodeId, preview.totalCost);
        break;
    }

    tower->setSprite(&assets_.getTowerTexture(selectedTowerType_));
    pad->tower = tower;
    pad->occupied = true;

    undoManager_.recordPlacement(game::systems::PlacementRecord{
        pad->padId,
        selectedTowerType_,
        preview.totalCost,
        powerNodeId
    });

    if (selectedTowerType_ == game::entities::TowerType::Ice) {
        rebuildSlowZonesAndReroute();
    }
}

void GameState::handleGameplayHudAction(game::ui::HudAction action) {
    switch (action) {
    case game::ui::HudAction::SelectNormalTower:
        selectedTowerType_ = game::entities::TowerType::Normal;
        break;
    case game::ui::HudAction::SelectIceTower:
        selectedTowerType_ = game::entities::TowerType::Ice;
        break;
    case game::ui::HudAction::SelectTeslaTower:
        selectedTowerType_ = game::entities::TowerType::Tesla;
        break;
    case game::ui::HudAction::SelectArtilleryTower:
        selectedTowerType_ = game::entities::TowerType::Artillery;
        break;
    case game::ui::HudAction::UndoPlacement:
        if (undoManager_.undoLastPlacement(gridMap_, powerGrid_, playerGold_)) {
            rebuildSlowZonesAndReroute();
        }
        break;
    case game::ui::HudAction::SkipIntermission:
        if (phase_ == GameplayPhase::IntermissionToStage2) {
            beginStage2Waves();
        }
        break;
    case game::ui::HudAction::TogglePause:
        paused_ = !paused_;
        break;
    case game::ui::HudAction::RestartGame:
        startCampaign();
        break;
    case game::ui::HudAction::ReturnToMenu:
        cleanupActiveStageEntities();
        gridMap_.unload();
        powerGrid_.clear();
        waveManager_.clear();
        undoManager_.clear();
        paused_ = false;
        SetMouseCursor(MOUSE_CURSOR_DEFAULT);
        phase_ = GameplayPhase::MainMenu;
        break;
    case game::ui::HudAction::None:
        break;
    }
}

void GameState::updateTowersAndCombat(float deltaTime) {
    const auto& pads = gridMap_.getTowerPads();
    for (unsigned int i = 0; i < pads.getSize(); ++i) {
        game::entities::Tower* tower = pads[i].tower;
        if (!pads[i].occupied || !tower) {
            continue;
        }
        tower->update(deltaTime);
        if (!tower->isReadyToFire()) {
            continue;
        }
        game::entities::Enemy* target = tower->acquireTarget(activeEnemies_);
        if (target) {
            game::entities::Projectile* proj = tower->fireAt(target);
            if (proj) {
                activeProjectiles_.push_back(proj);
            }
        }
    }
}

void GameState::updateProjectiles(float deltaTime) {
    auto* node = activeProjectiles_.getHead();
    while (node != nullptr) {
        game::entities::Projectile* proj = node->data;
        proj->update(deltaTime);

        if (proj->hasImpacted()) {
            const Vector2 impactPos = proj->getPosition();
            if (proj->getSplashRadius() > 0.0f) {
                const float rSq = proj->getSplashRadius() * proj->getSplashRadius();
                for (auto* eNode = activeEnemies_.getHead(); eNode != nullptr; eNode = eNode->next) {
                    game::entities::Enemy* enemy = eNode->data;
                    if (enemy && enemy->isActive() && distSquared(impactPos, enemy->getPosition()) <= rSq) {
                        enemy->takeDamage(proj->getDamage());
                    }
                }
                visualEffects_.push_back(VisualEffect{impactPos, proj->getSplashRadius(), 0.28f, 0.28f, {255, 130, 45, 220}, 0});
            } else {
                game::entities::Enemy* target = proj->getTarget();
                if (target && target->isActive()) {
                    target->takeDamage(proj->getDamage());
                    if (proj->getSlowDuration() > 0.0f) {
                        target->applySlow(proj->getSlowFactor(), proj->getSlowDuration());
                    }
                    if (proj->getStunDuration() > 0.0f) {
                        target->applyStun(proj->getStunDuration());
                        visualEffects_.push_back(VisualEffect{target->getPosition(), 42.0f, 0.22f, 0.22f, {120, 235, 255, 230}, 0});
                    }
                }
            }

            delete proj;
            node = activeProjectiles_.removeNode(node);
            continue;
        }

        node = node->next;
    }
}

void GameState::updateEnemies(float deltaTime) {
    auto* node = activeEnemies_.getHead();
    while (node != nullptr) {
        game::entities::Enemy* enemy = node->data;
        enemy->update(deltaTime);

        if (!enemy->isActive()) {
            if (enemy->hasReachedGoal()) {
                const int lost = enemy->getBreachDamage();
                playerLives_ = std::max(0, playerLives_ - lost);
                visualEffects_.push_back(VisualEffect{
                    {enemy->getPosition().x - 36.0f, enemy->getPosition().y - 24.0f},
                    24.0f,
                    1.0f,
                    1.0f,
                    {255, 75, 65, 255},
                    0,
                    lost
                });
            } else {
                const int reward = enemy->getGoldReward();
                playerGold_ += reward;
                visualEffects_.push_back(VisualEffect{
                    {enemy->getPosition().x, enemy->getPosition().y - 36.0f},
                    18.0f,
                    0.75f,
                    0.75f,
                    {255, 218, 70, 255},
                    reward,
                    0
                });
            }

            // Clear dangling target pointers on any in-flight projectiles before freeing enemy
            for (auto* pNode = activeProjectiles_.getHead(); pNode != nullptr; pNode = pNode->next) {
                if (pNode->data && pNode->data->getTarget() == enemy) {
                    pNode->data->clearTarget();
                }
            }

            delete enemy;
            node = activeEnemies_.removeNode(node); // Safe O(1) mid-list deletion returning next
            continue;
        }

        node = node->next;
    }
}

void GameState::updateVisualEffects(float deltaTime) {
    auto* node = visualEffects_.getHead();
    while (node != nullptr) {
        node->data.timer -= deltaTime;
        if (node->data.goldAmount > 0 || node->data.lifeLost > 0) {
            node->data.position.y -= 38.0f * deltaTime;
        }
        if (node->data.timer <= 0.0f) {
            node = visualEffects_.removeNode(node);
            continue;
        }
        node = node->next;
    }
}

game::ui::HudViewState GameState::buildHudViewState() const {
    game::ui::HudViewState view{};
    view.phase = phase_;
    view.gold = playerGold_;
    view.lives = playerLives_;
    view.currentWave = waveManager_.getCurrentWave();
    view.totalWaves = waveManager_.getTotalWaves();
    view.intermissionSecondsRemaining = intermissionTimer_;
    view.selectedTower = selectedTowerType_;
    view.canUndo = undoManager_.canUndo();
    view.paused = paused_;
    view.showInsufficientGold = (insufficientGoldTimer_ > 0.0f);

    if (hoveredPadId_ >= 0) {
        const auto* pad = gridMap_.getPad(hoveredPadId_);
        if (pad && !pad->occupied) {
            view.hoveredPadPos = pad->center;
            view.hoveredPadPreview = powerGrid_.previewPlacement(
                pad->center,
                game::entities::Tower::getBasePriceForType(selectedTowerType_)
            );
        }
    }

    return view;
}

void GameState::update(float deltaTime, Vector2 virtualMouse) {
    elapsedTime_ += deltaTime;

    switch (phase_) {
    case GameplayPhase::MainMenu: {
        const game::ui::MainMenuAction action = mainMenu_.update(deltaTime, virtualMouse);
        if (action == game::ui::MainMenuAction::Start) {
            startCampaign();
        } else if (action == game::ui::MainMenuAction::About) {
            phase_ = GameplayPhase::About;
        } else if (action == game::ui::MainMenuAction::Quit) {
            running_ = false;
        }
        break;
    }
    case GameplayPhase::About: {
        if (mainMenu_.updateAbout(virtualMouse)) {
            phase_ = GameplayPhase::MainMenu;
        }
        break;
    }
    case GameplayPhase::Stage1Gate:
    case GameplayPhase::IntermissionToStage2:
    case GameplayPhase::Stage2Campus: {
        if (insufficientGoldTimer_ > 0.0f) {
            insufficientGoldTimer_ = std::max(0.0f, insufficientGoldTimer_ - deltaTime);
        }

        if (IsKeyPressed(KEY_ESCAPE)) {
            paused_ = !paused_;
        }

        const game::ui::HudViewState hudState = buildHudViewState();
        const game::ui::HudAction hudAction = hud_.update(virtualMouse, hudState);
        if (hudAction != game::ui::HudAction::None) {
            handleGameplayHudAction(hudAction);
            if (phase_ == GameplayPhase::MainMenu) {
                return;
            }
        }

        if (paused_) {
            SetMouseCursor(MOUSE_CURSOR_DEFAULT);
            return;
        }

        const bool overHud = hud_.isMouseOverHud(virtualMouse, buildHudViewState());
        hoveredPadId_ = overHud ? -1 : gridMap_.findHoveredPad(virtualMouse);
        SetMouseCursor(hoveredPadId_ >= 0 ? MOUSE_CURSOR_POINTING_HAND : MOUSE_CURSOR_DEFAULT);

        if (hoveredPadId_ >= 0 && IsMouseButtonPressed(MOUSE_BUTTON_LEFT)) {
            tryPlaceTowerAtPad(hoveredPadId_);
        }

        if (phase_ == GameplayPhase::IntermissionToStage2) {
            intermissionTimer_ -= deltaTime;
            if (intermissionTimer_ <= 0.0f) {
                beginStage2Waves();
            }
            return;
        }

        waveManager_.update(deltaTime, gridMap_, assets_, activeEnemies_);
        updateTowersAndCombat(deltaTime);
        updateProjectiles(deltaTime);
        updateEnemies(deltaTime);
        updateVisualEffects(deltaTime);

        if (playerLives_ <= 0) {
            phase_ = GameplayPhase::GameOverDefeat;
            return;
        }

        if (waveManager_.isStageCleared(activeEnemies_)) {
            if (phase_ == GameplayPhase::Stage1Gate) {
                transitionToIntermissionStage2();
            } else if (phase_ == GameplayPhase::Stage2Campus) {
                phase_ = GameplayPhase::GameOverVictory;
            }
        }
        break;
    }
    case GameplayPhase::GameOverVictory:
    case GameplayPhase::GameOverDefeat: {
        SetMouseCursor(MOUSE_CURSOR_DEFAULT);
        const game::ui::HudAction action = hud_.update(virtualMouse, buildHudViewState());
        if (action == game::ui::HudAction::RestartGame || action == game::ui::HudAction::ReturnToMenu) {
            handleGameplayHudAction(action);
        } else if (IsKeyPressed(KEY_ESCAPE)) {
            handleGameplayHudAction(game::ui::HudAction::ReturnToMenu);
        }
        break;
    }
    }
}

void GameState::render() const {
    if (phase_ == GameplayPhase::MainMenu) {
        mainMenu_.render();
        return;
    }
    if (phase_ == GameplayPhase::About) {
        mainMenu_.renderAbout();
        return;
    }

    // 1. Background, pads, barricades & MST power wires
    gridMap_.render(hoveredPadId_);
    powerGrid_.renderWires();

    // Hovered pad range preview + live MST candidate wire preview
    if (hoveredPadId_ >= 0 && !paused_) {
        const auto* pad = gridMap_.getPad(hoveredPadId_);
        if (pad) {
            if (pad->occupied && pad->tower) {
                pad->tower->renderRangeIndicator();
            } else if (!pad->occupied) {
                const float range = game::entities::Tower::getRangeForType(selectedTowerType_);
                DrawCircleV(pad->center, range, {45, 170, 226, 26});
                DrawCircleLines(static_cast<int>(pad->center.x), static_cast<int>(pad->center.y), range, {45, 170, 226, 170});

                const int baseCost = game::entities::Tower::getBasePriceForType(selectedTowerType_);
                const auto preview = powerGrid_.previewPlacement(pad->center, baseCost);
                powerGrid_.renderPreviewWire(pad->center, preview.valid && playerGold_ >= preview.totalCost);
            }
        }
    }

    // 2. Painter's Algorithm Y-depth sorting across towers and enemies using custom mergeSort
    dsa::DynamicSafeArray<RenderableEntity> renderList;
    const auto& pads = gridMap_.getTowerPads();
    for (unsigned int i = 0; i < pads.getSize(); ++i) {
        if (pads[i].occupied && pads[i].tower) {
            renderList.push_back(RenderableEntity{pads[i].tower->getSortY(), pads[i].tower});
        }
    }
    for (auto* node = activeEnemies_.getHead(); node != nullptr; node = node->next) {
        if (node->data && node->data->isActive()) {
            renderList.push_back(RenderableEntity{node->data->getSortY(), node->data});
        }
    }

    dsa::algorithms::mergeSort(renderList, [](const RenderableEntity& a, const RenderableEntity& b) {
        return a.sortY < b.sortY;
    });

    for (unsigned int i = 0; i < renderList.getSize(); ++i) {
        renderList[i].entity->render();
    }

    // 3. Flying projectiles & transient combat effects
    for (auto* node = activeProjectiles_.getHead(); node != nullptr; node = node->next) {
        if (node->data && node->data->isActive()) {
            node->data->render();
        }
    }

    for (auto* node = visualEffects_.getHead(); node != nullptr; node = node->next) {
        const VisualEffect& fx = node->data;
        const float alphaRatio = std::clamp(fx.timer / fx.maxDuration, 0.0f, 1.0f);
        if (fx.goldAmount > 0) {
            char goldBuf[24];
            std::snprintf(goldBuf, sizeof(goldBuf), "+$%d", fx.goldAmount);
            Color c = fx.color;
            c.a = static_cast<unsigned char>(255.0f * alphaRatio);
            DrawTextEx(assets_.getPixelFont(), goldBuf, fx.position, 24.0f, 1.2f, c);
        } else if (fx.lifeLost > 0) {
            char lifeBuf[24];
            std::snprintf(lifeBuf, sizeof(lifeBuf), "-%d %s", fx.lifeLost, fx.lifeLost == 1 ? "LIFE" : "LIVES");
            Color c = fx.color;
            c.a = static_cast<unsigned char>(255.0f * alphaRatio);
            DrawTextEx(assets_.getPixelFont(), lifeBuf, fx.position, 26.0f, 1.3f, c);
        } else {
            Color c = fx.color;
            c.a = static_cast<unsigned char>(190.0f * alphaRatio);
            const float currentR = fx.radius * (1.25f - 0.35f * alphaRatio);
            DrawCircleV(fx.position, currentR, {c.r, c.g, c.b, static_cast<unsigned char>(c.a / 3)});
            DrawCircleLines(static_cast<int>(fx.position.x), static_cast<int>(fx.position.y), currentR, c);
        }
    }

    // 4. Top-level 1920x1080 HUD overlay
    hud_.render(buildHudViewState(), assets_.getPauseIcon(), assets_.getPixelFont());
}

bool GameState::shouldClose() const {
    return !running_;
}

} // namespace game::logic
