#include "logic/systems/WaveManager.h"

#include "ui/GameAssets.h"

#include <algorithm>
#include <cmath>

namespace game::systems {
namespace {

void enqueueGroup(dsa::Queue<EnemySpawnInfo>& q,
                  game::entities::EnemyType type,
                  unsigned int lane,
                  int count,
                  float interval,
                  float firstDelay,
                  bool reinforcedBoss = false) {
    for (int i = 0; i < count; ++i) {
        q.enqueue(EnemySpawnInfo{type, lane, i == 0 ? firstDelay : interval, reinforcedBoss});
    }
}

void applyPaverSpread(StageId stage,
                      unsigned int spreadIdx,
                      const dsa::DynamicSafeArray<unsigned int>& path,
                      dsa::DynamicSafeArray<Vector2>& waypoints) {
    if (waypoints.getSize() < 3) {
        return;
    }

    static constexpr float kStage1XOffsets[5] = {0.0f, -44.0f, 44.0f, -22.0f, 22.0f};
    static constexpr float kStage2XOffsets[5] = {0.0f, -18.0f, 18.0f, -9.0f, 9.0f};
    const float dx = (stage == StageId::Stage1Gate)
                         ? kStage1XOffsets[spreadIdx % 5]
                         : kStage2XOffsets[spreadIdx % 5];
    const float dyJitter = static_cast<float>(static_cast<int>((spreadIdx / 5) % 3) - 1) * 5.0f;

    for (unsigned int i = 1; i + 1 < waypoints.getSize(); ++i) {
        Vector2& pt = waypoints[i];
        if (stage == StageId::Stage1Gate) {
            if (pt.y <= 715.0f && pt.y >= 225.0f) {
                pt.x = std::clamp(pt.x + dx, 875.0f, 1045.0f);
                pt.y += dyJitter;
            }
        } else {
            // Keep Stage 2 spawns spread naturally across the central tuff-paver plaza (x = 875..1055)
            // without drifting into the plaza2/plazaL2 barricade coordinates.
            (void)path;
            if (pt.y >= 260.0f && pt.y <= 910.0f && pt.x >= 995.0f) {
                pt.x = std::clamp(pt.x + dx, 995.0f, 1060.0f);
                pt.y += dyJitter;
            }
        }
    }
}

} // namespace

void WaveManager::clear() {
    while (!spawnQueue_.empty()) {
        spawnQueue_.dequeue();
    }
    currentWave_ = 0;
    wavesCleared_ = 0;
    enemySpreadCounter_ = 0;
    pendingWaveBonusGold_ = 0;
    spawnTimer_ = 0.0f;
}

float WaveManager::getHpScaleForWave(unsigned int waveNum) {
    const unsigned int w = (waveNum > 0) ? (waveNum - 1) : 0;
    const float baseCurve = std::pow(1.28f, static_cast<float>(w));
    const float surge = (w >= 4)
                            ? (1.0f + 0.14f * std::pow(static_cast<float>(w - 3), 1.35f))
                            : 1.0f;
    return baseCurve * surge;
}

float WaveManager::getSpeedScaleForWave(unsigned int waveNum) {
    const unsigned int w = (waveNum > 0) ? (waveNum - 1) : 0;
    return std::min(2.15f, 1.0f + 0.065f * static_cast<float>(w));
}

void WaveManager::enqueueWave(unsigned int waveNum, float firstDelay) {
    const int w = static_cast<int>(waveNum);
    const int nCount = 4 + w * 2 + (w * w) / 4;
    const int sCount = 3 + w * 2 + (w * w) / 3;
    const int jCount = (w >= 2) ? ((w - 1) + (w * w) / 5) : 0;
    const int bossCount = (w >= 3) ? (1 + (w - 3) / 2) : 0;

    const float nInterval = std::max(0.22f, 1.25f - 0.10f * static_cast<float>(w - 1));
    const float sInterval = std::max(0.18f, 0.95f - 0.08f * static_cast<float>(w - 1));
    const float jInterval = std::max(0.55f, 2.00f - 0.15f * static_cast<float>(w - 1));

    if (activeStage_ == StageId::Stage1Gate) {
        // Interleave left/right lane bursts so Artillery splash cannot hit both lanes simultaneously
        const int leftN1 = nCount / 3;
        const int rightN1 = nCount / 3;
        const int remN = nCount - leftN1 - rightN1;
        const int leftS = sCount / 2;
        const int rightS = sCount - leftS;

        enqueueGroup(spawnQueue_, game::entities::EnemyType::Normal, 0, leftN1, nInterval, firstDelay);
        enqueueGroup(spawnQueue_, game::entities::EnemyType::Normal, 1, rightN1, nInterval, 0.45f);
        enqueueGroup(spawnQueue_, game::entities::EnemyType::Strider, 0, leftS, sInterval, 0.40f);
        enqueueGroup(spawnQueue_, game::entities::EnemyType::Strider, 1, rightS, sInterval, 0.35f);
        enqueueGroup(spawnQueue_, game::entities::EnemyType::Normal, 0, remN / 2, nInterval, 0.45f);
        enqueueGroup(spawnQueue_, game::entities::EnemyType::Normal, 1, remN - remN / 2, nInterval, 0.45f);

        if (jCount > 0) {
            const int leftJ = (jCount + 1) / 2;
            const int rightJ = jCount - leftJ;
            enqueueGroup(spawnQueue_, game::entities::EnemyType::Juggernaut, 0, leftJ, jInterval, 0.9f);
            if (rightJ > 0) {
                enqueueGroup(spawnQueue_, game::entities::EnemyType::Juggernaut, 1, rightJ, jInterval, 0.6f);
            }
        }
        if (bossCount > 0) {
            const int leftB = (bossCount + 1) / 2;
            const int rightB = bossCount - leftB;
            enqueueGroup(spawnQueue_, game::entities::EnemyType::Juggernaut, 0, leftB, 1.1f, 1.0f, true);
            if (rightB > 0) {
                enqueueGroup(spawnQueue_, game::entities::EnemyType::Juggernaut, 1, rightB, 1.1f, 0.6f, true);
            }
        }
    } else {
        // Stage 2: single main gate path on tuff-paver plaza (lane 0)
        enqueueGroup(spawnQueue_, game::entities::EnemyType::Normal, 0, nCount, nInterval, firstDelay);
        enqueueGroup(spawnQueue_, game::entities::EnemyType::Strider, 0, sCount, sInterval, 0.55f);
        if (jCount > 0) {
            enqueueGroup(spawnQueue_, game::entities::EnemyType::Juggernaut, 0, jCount, jInterval, 0.85f);
        }
        if (bossCount > 0) {
            enqueueGroup(spawnQueue_, game::entities::EnemyType::Juggernaut, 0, bossCount, 1.05f, 1.0f, true);
        }
    }

    if (!spawnQueue_.empty()) {
        spawnTimer_ = spawnQueue_.front().delayBeforeSpawn;
    }
}

void WaveManager::loadStageWaves(StageId stage) {
    clear();
    activeStage_ = stage;
    currentWave_ = 1;
    enqueueWave(1, 1.5f);
}

void WaveManager::update(float deltaTime,
                         const GridMap& grid,
                         const game::ui::GameAssets& assets,
                         dsa::DoublyLinkedList<game::entities::Enemy*>& activeEnemies) {
    if (spawnQueue_.empty()) {
        if (activeEnemies.empty() && currentWave_ > 0) {
            ++wavesCleared_;
            pendingWaveBonusGold_ += 40 + static_cast<int>(currentWave_) * 10;
            ++currentWave_;
            enqueueWave(currentWave_, 3.5f);
        }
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

            const float hpScale = getHpScaleForWave(currentWave_) * (info.reinforcedBoss ? 1.75f : 1.0f);
            enemy->scaleHealth(hpScale);
            enemy->scaleSpeed(getSpeedScaleForWave(currentWave_));
            if (info.reinforcedBoss) {
                enemy->setBreachDamage(5);
            }
            enemy->setSpriteSet(&assets.getEnemySprites(info.type));

            // Use Dijkstra whenever Ice Tower slow zones exist or on Stage 2 multi-lane plaza,
            // and BFS for fast uniform-cost road routing.
            auto path = (grid.hasSlowZones() || grid.getCurrentStage() == StageId::Stage2Campus)
                            ? grid.computePathDijkstra(spawnVertex)
                            : grid.computePathBFS(spawnVertex);
            auto waypoints = grid.extractWaypoints(path);
            applyPaverSpread(grid.getCurrentStage(), enemySpreadCounter_++, path, waypoints);
            enemy->setPath(std::move(path), std::move(waypoints));

            activeEnemies.push_back(enemy);
        }

        if (!spawnQueue_.empty()) {
            spawnTimer_ += spawnQueue_.front().delayBeforeSpawn;
        }
    }
}

} // namespace game::systems
