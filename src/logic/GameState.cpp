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
    audio_.init();
    audio_.setMusicTrack(game::audio::MusicTrack::MainMenu);
}

void GameState::shutdown() {
    cleanupActiveStageEntities();
    gridMap_.unload();
    powerGrid_.clear();
    waveManager_.clear();
    undoManager_.clear();
    audio_.unload();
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

    playerGold_ = 340;
    playerLives_ = 20;
    stage1WavesSurvived_ = 0;
    stage2WavesSurvived_ = 0;
    lastObservedWave_ = 1;
    paused_ = false;
    insufficientGoldTimer_ = 0.0f;
    gateDamageFlashTimer_ = 0.0f;
    hoveredPadId_ = -1;
    selectedTowerPadId_ = -1;
    selectedTowerType_ = game::entities::TowerType::Normal;

    gridMap_.loadStage(game::systems::StageId::Stage1Gate);
    powerGrid_.init(gridMap_.getGeneratorPosition(), 0.12f);
    waveManager_.loadStageWaves(game::systems::StageId::Stage1Gate);
    phase_ = GameplayPhase::Stage1Gate;

    audio_.setMusicTrack(game::audio::MusicTrack::Gameplay);
    audio_.playSfx(game::audio::SfxId::WaveStart);
}

void GameState::transitionToIntermissionStage2() {
    stage1WavesSurvived_ = waveManager_.getCurrentWave();
    cleanupActiveStageEntities();
    undoManager_.clear();

    playerGold_ += 280;
    playerLives_ = 20;
    lastObservedWave_ = 0;
    paused_ = false;
    insufficientGoldTimer_ = 0.0f;
    gateDamageFlashTimer_ = 0.0f;
    hoveredPadId_ = -1;
    selectedTowerPadId_ = -1;
    intermissionTimer_ = 90.0f;

    gridMap_.loadStage(game::systems::StageId::Stage2Campus);
    powerGrid_.init(gridMap_.getGeneratorPosition(), 0.12f);
    waveManager_.clear();
    phase_ = GameplayPhase::IntermissionToStage2;

    audio_.playSfx(game::audio::SfxId::StageTransition);
}

void GameState::beginStage2Waves() {
    waveManager_.loadStageWaves(game::systems::StageId::Stage2Campus);
    lastObservedWave_ = waveManager_.getCurrentWave();
    phase_ = GameplayPhase::Stage2Campus;
    audio_.playSfx(game::audio::SfxId::WaveStart);
}

void GameState::rebuildSlowZonesAndReroute() {
    gridMap_.resetSlowZones();

    const auto& pads = gridMap_.getTowerPads();
    for (unsigned int i = 0; i < pads.getSize(); ++i) {
        const auto& pad = pads[i];
        if (pad.occupied && pad.tower && pad.tower->getType() == game::entities::TowerType::Ice) {
            gridMap_.applySlowZone(pad.center, pad.tower->getRangeX(), pad.tower->getRangeY(), 5.0f);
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

    const int baseCost = game::entities::Tower::getBasePriceForType(selectedTowerType_) + pad->bonusCost;
    const auto preview = powerGrid_.previewPlacement(pad->center, baseCost);
    if (!preview.valid || playerGold_ < preview.totalCost) {
        insufficientGoldTimer_ = 1.6f; // Defensive insufficient-gold guard
        audio_.playSfx(game::audio::SfxId::UiError);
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

    if (pad->isSpecial) {
        tower->applyPadBonuses(pad->rangeMultiplier, pad->attackSpeedMultiplier);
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

    audio_.playSfx(pad->isSpecial ? game::audio::SfxId::TowerPlaceSpecial : game::audio::SfxId::TowerPlace);

    if (selectedTowerType_ == game::entities::TowerType::Ice) {
        rebuildSlowZonesAndReroute();
    }
}

void GameState::handleGameplayHudAction(game::ui::HudAction action) {
    switch (action) {
    case game::ui::HudAction::SelectNormalTower:
        selectedTowerType_ = game::entities::TowerType::Normal;
        audio_.playSfx(game::audio::SfxId::UiSelect, 1.0f, 0.04f);
        break;
    case game::ui::HudAction::SelectIceTower:
        selectedTowerType_ = game::entities::TowerType::Ice;
        audio_.playSfx(game::audio::SfxId::UiSelect, 1.0f, 0.04f);
        break;
    case game::ui::HudAction::SelectTeslaTower:
        selectedTowerType_ = game::entities::TowerType::Tesla;
        audio_.playSfx(game::audio::SfxId::UiSelect, 1.0f, 0.04f);
        break;
    case game::ui::HudAction::SelectArtilleryTower:
        selectedTowerType_ = game::entities::TowerType::Artillery;
        audio_.playSfx(game::audio::SfxId::UiSelect, 1.0f, 0.04f);
        break;
    case game::ui::HudAction::UndoPlacement:
        if (undoManager_.undoLastPlacement(gridMap_, powerGrid_, playerGold_)) {
            if (selectedTowerPadId_ >= 0) {
                const auto* selPad = gridMap_.getPad(selectedTowerPadId_);
                if (!selPad || !selPad->occupied) {
                    selectedTowerPadId_ = -1;
                }
            }
            audio_.playSfx(game::audio::SfxId::TowerUndo);
            rebuildSlowZonesAndReroute();
        } else {
            audio_.playSfx(game::audio::SfxId::UiError);
        }
        break;
    case game::ui::HudAction::SetTowerPrioritySmart:
    case game::ui::HudAction::SetTowerPriorityClosest:
    case game::ui::HudAction::SetTowerPriorityFurthest:
    case game::ui::HudAction::SetTowerPriorityHighestHp: {
        if (auto* selPad = gridMap_.getPad(selectedTowerPadId_); selPad && selPad->occupied && selPad->tower) {
            auto mode = game::entities::TargetPriority::SmartRisk;
            if (action == game::ui::HudAction::SetTowerPriorityClosest) {
                mode = game::entities::TargetPriority::ClosestToGoal;
            } else if (action == game::ui::HudAction::SetTowerPriorityFurthest) {
                mode = game::entities::TargetPriority::FurthestFromGoal;
            } else if (action == game::ui::HudAction::SetTowerPriorityHighestHp) {
                mode = game::entities::TargetPriority::HighestHp;
            }
            selPad->tower->setPriority(mode);
            audio_.playSfx(game::audio::SfxId::UiSelect, 1.0f, 0.05f);
        }
        break;
    }
    case game::ui::HudAction::CloseTowerInspector:
        selectedTowerPadId_ = -1;
        audio_.playSfx(game::audio::SfxId::MenuClick);
        break;
    case game::ui::HudAction::SkipIntermission:
        if (phase_ == GameplayPhase::IntermissionToStage2) {
            audio_.playSfx(game::audio::SfxId::MenuClick);
            beginStage2Waves();
        }
        break;
    case game::ui::HudAction::TogglePause:
        paused_ = !paused_;
        audio_.playSfx(game::audio::SfxId::MenuClick);
        break;
    case game::ui::HudAction::ToggleMute:
        audio_.toggleMute();
        if (!audio_.isMuted()) {
            audio_.playSfx(game::audio::SfxId::UiSelect);
        }
        break;
    case game::ui::HudAction::RestartGame:
        audio_.playSfx(game::audio::SfxId::MenuClick);
        startCampaign();
        break;
    case game::ui::HudAction::ReturnToMenu:
        audio_.playSfx(game::audio::SfxId::MenuClick);
        cleanupActiveStageEntities();
        gridMap_.unload();
        powerGrid_.clear();
        waveManager_.clear();
        undoManager_.clear();
        paused_ = false;
        selectedTowerPadId_ = -1;
        SetMouseCursor(MOUSE_CURSOR_DEFAULT);
        phase_ = GameplayPhase::MainMenu;
        audio_.setMusicTrack(game::audio::MusicTrack::MainMenu);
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
                switch (tower->getType()) {
                case game::entities::TowerType::Normal:
                    audio_.playSfx(game::audio::SfxId::FireNormal, 0.90f, 0.10f);
                    break;
                case game::entities::TowerType::Ice:
                    audio_.playSfx(game::audio::SfxId::FireIce, 0.95f, 0.08f);
                    break;
                case game::entities::TowerType::Tesla:
                    audio_.playSfx(game::audio::SfxId::FireTesla, 0.95f, 0.08f);
                    break;
                case game::entities::TowerType::Artillery:
                    audio_.playSfx(game::audio::SfxId::FireArtillery, 1.0f, 0.07f);
                    break;
                }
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
                audio_.playSfx(game::audio::SfxId::ArtilleryBlast, 1.0f, 0.07f);
            } else {
                game::entities::Enemy* target = proj->getTarget();
                if (target && target->isActive()) {
                    target->takeDamage(proj->getDamage());
                    audio_.playSfx(game::audio::SfxId::EnemyHit, 0.85f, 0.12f);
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
                gateDamageFlashTimer_ = 0.45f;
                audio_.playSfx(game::audio::SfxId::GateBreach, 1.0f, 0.04f);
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
                switch (enemy->getType()) {
                case game::entities::EnemyType::Juggernaut:
                    audio_.playSfx(game::audio::SfxId::DeathJuggernaut, 1.0f, 0.06f);
                    break;
                case game::entities::EnemyType::Strider:
                    audio_.playSfx(game::audio::SfxId::DeathStrider, 0.90f, 0.10f);
                    break;
                case game::entities::EnemyType::Normal:
                    audio_.playSfx(game::audio::SfxId::DeathNormal, 0.90f, 0.10f);
                    break;
                }
                audio_.playSfx(game::audio::SfxId::GoldCoin, 0.72f, 0.04f);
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
    view.waveThreatMultiplier = game::systems::WaveManager::getHpScaleForWave(view.currentWave);
    view.stage1WavesSurvived = stage1WavesSurvived_;
    view.stage2WavesSurvived = stage2WavesSurvived_;
    view.intermissionSecondsRemaining = intermissionTimer_;
    view.selectedTower = selectedTowerType_;
    view.canUndo = undoManager_.canUndo();
    view.paused = paused_;
    view.muted = audio_.isMuted();
    view.showInsufficientGold = (insufficientGoldTimer_ > 0.0f);

    if (hoveredPadId_ >= 0) {
        const auto* pad = gridMap_.getPad(hoveredPadId_);
        if (pad && !pad->occupied) {
            view.hoveredPadPos = pad->center;
            view.hoveredPadIsSpecial = pad->isSpecial;
            view.hoveredPadBonusCost = pad->bonusCost;
            view.hoveredPadPreview = powerGrid_.previewPlacement(
                pad->center,
                game::entities::Tower::getBasePriceForType(selectedTowerType_) + pad->bonusCost
            );
        }
    }

    if (selectedTowerPadId_ >= 0) {
        const auto* selPad = gridMap_.getPad(selectedTowerPadId_);
        if (selPad && selPad->occupied && selPad->tower) {
            view.hasSelectedTower = true;
            view.selectedTowerPos = selPad->center;
            view.selectedTowerName = selPad->tower->getName();
            view.selectedTowerIsSpecial = selPad->isSpecial;
            view.selectedTowerPriority = selPad->tower->getPriority();
        }
    }

    return view;
}

void GameState::update(float deltaTime, Vector2 virtualMouse) {
    elapsedTime_ += deltaTime;
    const bool duckMusic = paused_ || (phase_ == GameplayPhase::IntermissionToStage2) ||
                           (phase_ == GameplayPhase::GameOverDefeat) || (phase_ == GameplayPhase::GameOverVictory);
    audio_.update(deltaTime, duckMusic);

    switch (phase_) {
    case GameplayPhase::MainMenu: {
        const game::ui::MainMenuAction action = mainMenu_.update(deltaTime, virtualMouse);
        if (mainMenu_.consumeHoverSoundTrigger()) {
            audio_.playSfx(game::audio::SfxId::MenuHover);
        }
        if (action == game::ui::MainMenuAction::Start) {
            audio_.playSfx(game::audio::SfxId::MenuClick);
            startCampaign();
        } else if (action == game::ui::MainMenuAction::About) {
            audio_.playSfx(game::audio::SfxId::MenuClick);
            phase_ = GameplayPhase::About;
        } else if (action == game::ui::MainMenuAction::Quit) {
            running_ = false;
        }
        break;
    }
    case GameplayPhase::About: {
        const bool back = mainMenu_.updateAbout(virtualMouse);
        if (mainMenu_.consumeHoverSoundTrigger()) {
            audio_.playSfx(game::audio::SfxId::MenuHover);
        }
        if (back) {
            audio_.playSfx(game::audio::SfxId::MenuClick);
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
        if (gateDamageFlashTimer_ > 0.0f) {
            gateDamageFlashTimer_ = std::max(0.0f, gateDamageFlashTimer_ - deltaTime);
        }

        if (IsKeyPressed(KEY_ESCAPE)) {
            paused_ = !paused_;
            audio_.playSfx(game::audio::SfxId::MenuClick);
        }

        const game::ui::HudViewState hudState = buildHudViewState();
        const game::ui::HudAction hudAction = hud_.update(deltaTime, virtualMouse, hudState);
        if (hud_.consumeHoverSoundTrigger()) {
            audio_.playSfx(game::audio::SfxId::MenuHover);
        }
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

        if (IsMouseButtonPressed(MOUSE_BUTTON_RIGHT)) {
            selectedTowerPadId_ = -1;
        } else if (!overHud && IsMouseButtonPressed(MOUSE_BUTTON_LEFT)) {
            if (hoveredPadId_ >= 0) {
                const auto* clickedPad = gridMap_.getPad(hoveredPadId_);
                if (clickedPad && clickedPad->occupied && clickedPad->tower) {
                    selectedTowerPadId_ = hoveredPadId_;
                    audio_.playSfx(game::audio::SfxId::UiSelect, 0.9f, 0.04f);
                } else {
                    selectedTowerPadId_ = -1;
                    tryPlaceTowerAtPad(hoveredPadId_);
                }
            } else {
                selectedTowerPadId_ = -1;
            }
        }

        if (phase_ == GameplayPhase::IntermissionToStage2) {
            intermissionTimer_ -= deltaTime;
            if (intermissionTimer_ <= 0.0f) {
                beginStage2Waves();
            }
            return;
        }

        waveManager_.update(deltaTime, gridMap_, assets_, activeEnemies_);
        if (waveManager_.getCurrentWave() != lastObservedWave_ && waveManager_.getCurrentWave() > 1) {
            lastObservedWave_ = waveManager_.getCurrentWave();
            audio_.playSfx(game::audio::SfxId::WaveStart);
        }
        const int waveBonus = waveManager_.consumeWaveBonusGold();
        if (waveBonus > 0) {
            playerGold_ += waveBonus;
            audio_.playSfx(game::audio::SfxId::GoldCoin);
            visualEffects_.push_back(VisualEffect{
                {550.0f, 76.0f},
                20.0f,
                1.10f,
                1.10f,
                {255, 224, 80, 255},
                waveBonus,
                0
            });
        }

        updateTowersAndCombat(deltaTime);
        updateProjectiles(deltaTime);
        updateEnemies(deltaTime);
        updateVisualEffects(deltaTime);

        if (playerLives_ <= 0) {
            if (phase_ == GameplayPhase::Stage1Gate) {
                transitionToIntermissionStage2();
            } else if (phase_ == GameplayPhase::Stage2Campus) {
                stage2WavesSurvived_ = waveManager_.getCurrentWave();
                phase_ = GameplayPhase::GameOverDefeat;
                audio_.playSfx(game::audio::SfxId::GameOver);
            }
            return;
        }
        break;
    }
    case GameplayPhase::GameOverVictory:
    case GameplayPhase::GameOverDefeat: {
        SetMouseCursor(MOUSE_CURSOR_DEFAULT);
        const game::ui::HudAction action = hud_.update(deltaTime, virtualMouse, buildHudViewState());
        if (hud_.consumeHoverSoundTrigger()) {
            audio_.playSfx(game::audio::SfxId::MenuHover);
        }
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

    // Selected placed tower persistent range ring + pad selection glow
    if (selectedTowerPadId_ >= 0 && !paused_) {
        const auto* selPad = gridMap_.getPad(selectedTowerPadId_);
        if (selPad && selPad->occupied && selPad->tower) {
            if (selectedTowerPadId_ != hoveredPadId_) {
                selPad->tower->renderRangeIndicator();
            }
            DrawCircleLines(static_cast<int>(selPad->center.x), static_cast<int>(selPad->center.y), 46.0f, {255, 220, 75, 250});
            DrawCircleLines(static_cast<int>(selPad->center.x), static_cast<int>(selPad->center.y), 49.0f, {70, 195, 245, 220});
        }
    }

    // Hovered pad range preview + live MST candidate wire preview
    if (hoveredPadId_ >= 0 && !paused_) {
        const auto* pad = gridMap_.getPad(hoveredPadId_);
        if (pad) {
            if (pad->occupied && pad->tower) {
                pad->tower->renderRangeIndicator();
            } else if (!pad->occupied) {
                const float rangeY = game::entities::Tower::getRangeForType(selectedTowerType_) * pad->rangeMultiplier;
                const float rangeX = rangeY * game::entities::Tower::kOvalHorizontalRatio;
                const Color ellipseFill = pad->isSpecial ? Color{255, 200, 50, 34} : Color{45, 170, 226, 26};
                const Color ellipseRing = pad->isSpecial ? Color{255, 215, 75, 205} : Color{45, 170, 226, 175};
                DrawEllipse(static_cast<int>(pad->center.x), static_cast<int>(pad->center.y), rangeX, rangeY, ellipseFill);
                DrawEllipseLines(static_cast<int>(pad->center.x), static_cast<int>(pad->center.y), rangeX, rangeY, ellipseRing);

                const int baseCost = game::entities::Tower::getBasePriceForType(selectedTowerType_) + pad->bonusCost;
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

    // 4. Diegetic Gate / CS Building health bar & sleek 1920x1080 HUD overlay
    gridMap_.renderObjectiveHealthBar(playerLives_, 20, gateDamageFlashTimer_, assets_.getPixelFont());
    hud_.render(buildHudViewState(), assets_);
}

bool GameState::shouldClose() const {
    return !running_;
}

} // namespace game::logic
