#pragma once

#include "logic/dsa/structures/DoublyLinkedList.h"
#include "logic/dsa/structures/Queue.h"
#include "logic/entities/Enemy.h"
#include "logic/systems/GridMap.h"

namespace game::ui {
class GameAssets;
}

namespace game::systems {

/**
 * @brief Scheduled FIFO spawn entry queued inside WaveManager.
 */
struct EnemySpawnInfo {
    game::entities::EnemyType type{game::entities::EnemyType::Normal};
    unsigned int spawnLaneIndex{0};
    float delayBeforeSpawn{1.0f};
};

/**
 * @brief FIFO wave scheduler popping EnemySpawnInfo entries from a custom Queue.
 */
class WaveManager {
public:
    WaveManager() = default;
    ~WaveManager() = default;

    /**
     * @brief Enqueues all scripted enemy spawns for the given @p stage.
     * @param stage Active stage identifier.
     */
    void loadStageWaves(StageId stage);

    /**
     * @brief Drains any remaining entries from the spawn queue.
     */
    void clear();

    /**
     * @brief Advances wave spawn timers and pushes newly spawned enemies into @p activeEnemies.
     * @param deltaTime Elapsed frame time in seconds.
     * @param grid Stage navigation map used to resolve spawn positions and initial paths.
     * @param assets Sprite atlas providing 4-frame enemy sprite sets.
     * @param activeEnemies DoublyLinkedList holding live enemies in the stage.
     */
    void update(float deltaTime,
                const GridMap& grid,
                const game::ui::GameAssets& assets,
                dsa::DoublyLinkedList<game::entities::Enemy*>& activeEnemies);

    /**
     * @brief Checks whether all scripted spawns in the queue have been emitted.
     * @return true if the spawn queue is empty.
     */
    bool isQueueEmpty() const { return spawnQueue_.empty(); }

    /**
     * @brief Checks whether both the spawn queue and active enemy list are empty.
     * @param activeEnemies Live enemy list on the stage.
     * @return true when the stage's waves are completely cleared.
     */
    bool isStageCleared(const dsa::DoublyLinkedList<game::entities::Enemy*>& activeEnemies) const {
        return spawnQueue_.empty() && activeEnemies.empty();
    }

    unsigned int getCurrentWave() const { return currentWave_; }
    unsigned int getTotalWaves() const { return totalWaves_; }
    unsigned int getRemainingSpawns() const { return spawnQueue_.getSize(); }

private:
    dsa::Queue<EnemySpawnInfo> spawnQueue_{};
    unsigned int currentWave_{0};
    unsigned int totalWaves_{0};
    unsigned int initialQueueCount_{0};
    float spawnTimer_{0.0f};
};

} // namespace game::systems
