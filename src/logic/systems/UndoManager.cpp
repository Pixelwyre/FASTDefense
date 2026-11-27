#include "logic/systems/UndoManager.h"

#include "logic/entities/Tower.h"

namespace game::systems {

void UndoManager::recordPlacement(const PlacementRecord& record) {
    undoStack_.push(record);
}

void UndoManager::clear() {
    while (!undoStack_.empty()) {
        undoStack_.pop();
    }
}

bool UndoManager::undoLastPlacement(GridMap& grid, PowerGrid& powerGrid, int& playerGold) {
    if (undoStack_.empty()) {
        return false; // Defensive empty-stack guard
    }

    const PlacementRecord record = undoStack_.top();
    undoStack_.pop();

    TowerPad* pad = grid.getPad(record.padId);
    if (pad && pad->occupied) {
        delete pad->tower;
        pad->tower = nullptr;
        pad->occupied = false;
    }

    powerGrid.removeLastTowerNode();
    playerGold += record.goldSpent;
    return true;
}

} // namespace game::systems
