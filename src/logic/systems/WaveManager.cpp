#include "logic/systems/WaveManager.h"

#include "ui/GameAssets.h"

namespace game::systems {
namespace {

void enqueueGroup(dsa::Queue<EnemySpawnInfo>& q,
                  game::entities::EnemyType type,
                  unsigned int lane,
                  int count,
                  float interval,
                  float firstDelay) {
    for (int i = 0; i < count; ++i) {
        q.enqueue(EnemySpawnInfo{type, lane, i == 0 ? firstDelay : interval});
    }
}

} // namespace

void WaveManager::clear() {
    while (!spawnQueue_.empty()) {
        spawnQueue_.dequeue();
    }
    currentWave_ = 0;
    totalWaves_ = 0;
    spawnTimer_ = 0.0f;
}

void WaveManager::loadStageWaves(StageId stage) {
    clear();

    if (stage == StageId::Stage1Gate) {
        totalWaves_ = 3;
        currentWave_ = 1;

        // Wave 1: Normal & Strider scouts from left and right road ends
        enqueueGroup(spawnQueue_, game::entities::EnemyType::Normal, 0, 4, 1.35f, 1.5f);
        enqueueGroup(spawnQueue_, game::entities::EnemyType::Strider, 1, 4, 1.05f, 2.2f);

        // Wave 2: Mixed rushers + first Juggernaut tank
        enqueueGroup(spawnQueue_, game::entities::EnemyType::Strider, 0, 5, 0.85f, 5.5f);
        enqueueGroup(spawnQueue_, game::entities::EnemyType::Normal, 1, 5, 1.05f, 1.4f);
        enqueueGroup(spawnQueue_, game::entities::EnemyType::Juggernaut, 0, 1, 2.0f, 1.8f);

        // Wave 3: Twin Juggernauts + fast flankers
        enqueueGroup(spawnQueue_, game::entities::EnemyType::Juggernaut, 0, 1, 2.5f, 5.0f);
        enqueueGroup(spawnQueue_, game::entities::EnemyType::Juggernaut, 1, 1, 2.5f, 1.5f);
        enqueueGroup(spawnQueue_, game::entities::EnemyType::Strider, 0, 6, 0.70f, 1.0f);
        enqueueGroup(spawnQueue_, game::entities::EnemyType::Normal, 1, 6, 0.90f, 1.0f);
    } else {
        totalWaves_ = 4;
        currentWave_ = 1;

        // Stage 2 Courtyard: 3 spawns (0: bottom double gate, 1: bottom-left gate, 2: top-right arch)
        enqueueGroup(spawnQueue_, game::entities::EnemyType::Normal, 0, 5, 1.15f, 1.5f);
        enqueueGroup(spawnQueue_, game::entities::EnemyType::Strider, 2, 5, 0.90f, 1.8f);

        enqueueGroup(spawnQueue_, game::entities::EnemyType::Normal, 1, 5, 1.00f, 5.5f);
        enqueueGroup(spawnQueue_, game::entities::EnemyType::Juggernaut, 0, 2, 2.40f, 1.5f);

        enqueueGroup(spawnQueue_, game::entities::EnemyType::Strider, 2, 7, 0.70f, 5.0f);
        enqueueGroup(spawnQueue_, game::entities::EnemyType::Juggernaut, 1, 2, 2.20f, 1.5f);
        enqueueGroup(spawnQueue_, game::entities::EnemyType::Normal, 0, 6, 0.85f, 1.0f);

        // Final Campus Assault
        enqueueGroup(spawnQueue_, game::entities::EnemyType::Juggernaut, 0, 2, 2.00f, 5.0f);
        enqueueGroup(spawnQueue_, game::entities::EnemyType::Juggernaut, 2, 2, 2.00f, 1.5f);
        enqueueGroup(spawnQueue_, game::entities::EnemyType::Strider, 1, 8, 0.60f, 1.0f);
    }

    if (!spawnQueue_.empty()) {
        spawnTimer_ = spawnQueue_.front().delayBeforeSpawn;
    }
    initialQueueCount_ = spawnQueue_.getSize();
}

void WaveManager::update(float deltaTime,
                         const GridMap& grid,
                         const game::ui::GameAssets& assets,
                         dsa::DoublyLinkedList<game::entities::Enemy*>& activeEnemies) {
    if (spawnQueue_.empty()) {
        return;
    }

    spawnTimer_ -= deltaTime;
    while (!spawnQueue_.empty() && spawnTimer_ <= 0.0f) {
        const EnemySpawnInfo info = spawnQueue_.front();
        spawnQueue_.dequeue();

        const auto& spawns = grid.getSpawnVertices();
        if (!spawns.empty()) {
            const unsigned int spawnVertex = spawns[info.spawnLaneIndex % spawns.getSize()];
            const Vector2 spawnPos = grid.getNavGraph().getVertex(spawnVertex).worldPos;

            game::entities::Enemy* enemy = nullptr;
            if (info.type == game::entities::EnemyType::Strider) {
                enemy = new game::entities::StriderEnemy(spawnPos);
            } else if (info.type == game::entities::EnemyType::Juggernaut) {
                enemy = new game::entities::JuggernautEnemy(spawnPos);
            } else {
                enemy = new game::entities::NormalEnemy(spawnPos);
            }

            enemy->setSpriteSet(&assets.getEnemySprites(info.type));

            // Use Dijkstra whenever Ice Tower slow zones exist or on Stage 2 multi-weight terrain,
            // and BFS for fast uniform-cost road routing.
            auto path = (grid.hasSlowZones() || grid.getCurrentStage() == StageId::Stage2Campus)
                            ? grid.computePathDijkstra(spawnVertex)
                            : grid.computePathBFS(spawnVertex);
            auto waypoints = grid.extractWaypoints(path);
            enemy->setPath(std::move(path), std::move(waypoints));

            activeEnemies.push_back(enemy);
        }

        if (initialQueueCount_ > 0 && totalWaves_ > 0) {
            const unsigned int spawnedCount = initialQueueCount_ - spawnQueue_.getSize();
            const unsigned int waveIndex = 1 + (spawnedCount * totalWaves_) / (initialQueueCount_ + 1);
            currentWave_ = waveIndex > totalWaves_ ? totalWaves_ : waveIndex;
        }

        if (!spawnQueue_.empty()) {
            spawnTimer_ += spawnQueue_.front().delayBeforeSpawn;
        }
    }
}

} // namespace game::systems
