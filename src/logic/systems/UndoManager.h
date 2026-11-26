#pragma once

#include "logic/dsa/structures/Stack.h"
#include "logic/entities/Tower.h"
#include "logic/systems/GridMap.h"
#include "logic/systems/PowerGrid.h"

namespace game::systems {

/**
 * @brief LIFO placement snapshot enabling tower undo and full gold+wire refund during setup phases.
 */
struct PlacementRecord {
    int padId{-1};
    game::entities::TowerType towerType{game::entities::TowerType::Normal};
    int goldSpent{0};
    unsigned int powerNodeId{0};
};

/**
 * @brief Stack-backed undo controller for tower placements during 90-second intermissions.
 */
class UndoManager {
public:
    UndoManager() = default;
    ~UndoManager() = default;

    /**
     * @brief Pushes a tower placement record onto the LIFO undo stack.
     * @param record Placement metadata including total gold spent (base + MST wire surcharge).
     */
    void recordPlacement(const PlacementRecord& record);

    /**
     * @brief Checks whether at least one placement can be undone.
     * @return true if the undo stack is non-empty.
     */
    bool canUndo() const { return !undoStack_.empty(); }

    /**
     * @brief Safely reverts the most recent tower placement, freeing the pad, updating MST wires, and refunding gold.
     * @note Safely no-ops if the undo stack is empty.
     * @param grid Stage GridMap owning the tower pad.
     * @param powerGrid Stage PowerGrid to update MST wires.
     * @param playerGold Player's gold balance incremented by the refunded total cost.
     * @return true if an undo was performed, false if stack was empty.
     */
    bool undoLastPlacement(GridMap& grid, PowerGrid& powerGrid, int& playerGold);

    /**
     * @brief Clears all stored undo history (e.g., when transitioning stages).
     */
    void clear();

    unsigned int getHistorySize() const { return undoStack_.getSize(); }

private:
    dsa::Stack<PlacementRecord> undoStack_{};
};

} // namespace game::systems
