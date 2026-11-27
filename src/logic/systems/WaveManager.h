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
    bool reinforcedBoss{false};
};

/**
 * @brief FIFO wave scheduler popping EnemySpawnInfo entries from a custom Queue.
 */
class WaveManager {
public:
    WaveManager() = default;
    ~WaveManager() = default;

    /**
     * @brief Initializes infinite escalating wave scheduling for the given @p stage.
     * @param stage Active stage identifier.
     */
    void loadStageWaves(StageId stage);

    /**
     * @brief Drains any remaining entries from the spawn queue.
     */
    void clear();

    /**
     * @brief Advances wave spawn timers, enqueues subsequent infinite waves, and spawns enemies.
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
     * @brief Checks whether all scripted spawns in the current wave queue have been emitted.
     * @return true if the spawn queue is empty.
     */
    bool isQueueEmpty() const { return spawnQueue_.empty(); }

    /**
     * @brief Returns and clears accumulated wave-clear bonus gold.
     */
    int consumeWaveBonusGold() {
        const int bonus = pendingWaveBonusGold_;
        pendingWaveBonusGold_ = 0;
        return bonus;
    }

    unsigned int getCurrentWave() const { return currentWave_; }
    unsigned int getWavesCleared() const { return wavesCleared_; }
    unsigned int getRemainingSpawns() const { return spawnQueue_.getSize(); }

    static float getHpScaleForWave(unsigned int waveNum);
    static float getSpeedScaleForWave(unsigned int waveNum);

private:
    void enqueueWave(unsigned int waveNum, float firstDelay);

    dsa::Queue<EnemySpawnInfo> spawnQueue_{};
    StageId activeStage_{StageId::Stage1Gate};
    unsigned int currentWave_{0};
    unsigned int wavesCleared_{0};
    unsigned int enemySpreadCounter_{0};
    int pendingWaveBonusGold_{0};
    float spawnTimer_{0.0f};
};

} // namespace game::systems
