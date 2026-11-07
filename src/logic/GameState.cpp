#include "logic/GameState.h"

namespace game::logic {

GameState::GameState() = default;

void GameState::update(float deltaTime) {
    elapsedTime_ += deltaTime;
    // Later: update player, enemies, bullets, etc.
}

void GameState::render() const {
    // Later: draw the game world.
}

bool GameState::shouldClose() const {
    return !running_;
}

} // namespace game::logic

