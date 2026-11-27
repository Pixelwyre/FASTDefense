#include "logic/systems/GridMap.h"

#include "logic/dsa/algorithms/Algos.h"
#include "ui/Viewport.h"

#include <algorithm>
#include <cmath>
#include <string>

namespace game::systems {
namespace {

float distBetween(Vector2 a, Vector2 b) {
    const float dx = b.x - a.x;
    const float dy = b.y - a.y;
    return std::sqrt(dx * dx + dy * dy);
}

} // namespace

GridMap::~GridMap() {
    unload();
}

Texture2D GridMap::loadMapTexture(const char* relativePath) {
    const std::string localPath = std::string("assets/") + relativePath;
    const std::string parentPath = std::string("../assets/") + relativePath;
    const char* resolved = FileExists(localPath.c_str()) ? localPath.c_str() : parentPath.c_str();
    Texture2D tex = LoadTexture(resolved);
    if (tex.id != 0) {
        SetTextureFilter(tex, TEXTURE_FILTER_BILINEAR);
    }
    return tex;
}

void GridMap::unload() {
    if (backgroundTexture_.id != 0) {
        UnloadTexture(backgroundTexture_);
        backgroundTexture_ = {};
    }
    navGraph_.clear();
    blockedMask_.clear();
    barricadeCandidates_.clear();
    towerPads_.clear();
    spawnVertices_.clear();
    objectiveVertex_ = 0;
    hasSlowZones_ = false;
}

void GridMap::addPad(Vector2 center) {
    const int id = static_cast<int>(towerPads_.getSize());
    towerPads_.push_back(TowerPad{id, center, 50.0f, false, nullptr});
}

void GridMap::connectNodes(unsigned int a, unsigned int b) {
    const TileNode& na = navGraph_.getVertex(a);
    const TileNode& nb = navGraph_.getVertex(b);
    const float weight = std::max(na.baseWeight, nb.baseWeight);
    navGraph_.addEdge(a, b, weight);
}

void GridMap::loadStage(StageId stage) {
    unload();
    currentStage_ = stage;

    if (stage == StageId::Stage1Gate) {
        backgroundTexture_ = loadMapTexture("maps/map_01_campus_gate.png");
        buildStage1GraphAndPads();
    } else {
        backgroundTexture_ = loadMapTexture("maps/map_02_campus_courtyard.png");
        buildStage2GraphAndPads();
    }
}

void GridMap::buildStage1GraphAndPads() {
    generatorPos_ = {1255.0f, 195.0f};

    // 15 tower build pads aligned to the stone diamond pads on map_01_campus_gate.png
    addPad({720.0f, 275.0f});
    addPad({715.0f, 375.0f});
    addPad({615.0f, 445.0f});
    addPad({715.0f, 515.0f});
    addPad({715.0f, 650.0f});

    addPad({1205.0f, 375.0f});
    addPad({1315.0f, 445.0f});
    addPad({1205.0f, 515.0f});
    addPad({1205.0f, 650.0f});

    addPad({595.0f, 855.0f});
    addPad({715.0f, 855.0f});
    addPad({1205.0f, 855.0f});
    addPad({1335.0f, 855.0f});
    addPad({365.0f, 845.0f});
    addPad({1620.0f, 845.0f});

    // Navigation graph waypoints strictly on bottom asphalt road & central red-brick walkway
    // (main road/spine weight 1.0f; inner-brick sub-lanes weight 1.35f for Ice rerouting)
    auto addNode = [&](Vector2 pos, TileType terrain, float w) -> unsigned int {
        const unsigned int id = navGraph_.getVertexCount();
        return navGraph_.addVertex(TileNode{id, pos, terrain, w});
    };

    const unsigned int spawnLeft   = addNode({25.0f, 990.0f},   TileType::WalkableRoad, 1.0f);  // 0
    const unsigned int roadL1      = addNode({340.0f, 990.0f},  TileType::WalkableRoad, 1.0f);  // 1
    const unsigned int roadL2      = addNode({660.0f, 990.0f},  TileType::WalkableRoad, 1.0f);  // 2
    const unsigned int centerEntry = addNode({960.0f, 990.0f},  TileType::WalkableRoad, 1.0f);  // 3
    const unsigned int roadR2      = addNode({1260.0f, 990.0f}, TileType::WalkableRoad, 1.0f);  // 4
    const unsigned int roadR1      = addNode({1600.0f, 990.0f}, TileType::WalkableRoad, 1.0f);  // 5
    const unsigned int spawnRight  = addNode({1895.0f, 990.0f}, TileType::WalkableRoad, 1.0f);  // 6

    const unsigned int curbGap     = addNode({960.0f, 845.0f},  TileType::WalkableRoad, 1.0f);  // 7
    const unsigned int walk1       = addNode({960.0f, 705.0f},  TileType::WalkableRoad, 1.0f);  // 8
    const unsigned int walk2       = addNode({960.0f, 540.0f},  TileType::WalkableRoad, 1.0f);  // 9
    const unsigned int walk3       = addNode({960.0f, 380.0f},  TileType::WalkableRoad, 1.0f);  // 10
    const unsigned int walk4       = addNode({960.0f, 235.0f},  TileType::WalkableRoad, 1.0f);  // 11
    const unsigned int gateGoal    = addNode({960.0f, 160.0f},  TileType::WalkableRoad, 1.0f);  // 12

    // Parallel inner-brick sub-lanes inside central walkway (x = 860..1060, clear of hedges)
    const unsigned int brickL1     = addNode({905.0f, 610.0f},  TileType::WalkableRoad, 1.35f); // 13
    const unsigned int brickL2     = addNode({905.0f, 460.0f},  TileType::WalkableRoad, 1.35f); // 14
    const unsigned int brickL3     = addNode({905.0f, 310.0f},  TileType::WalkableRoad, 1.35f); // 15

    const unsigned int brickR1     = addNode({1015.0f, 610.0f}, TileType::WalkableRoad, 1.35f); // 16
    const unsigned int brickR2     = addNode({1015.0f, 460.0f}, TileType::WalkableRoad, 1.35f); // 17
    const unsigned int brickR3     = addNode({1015.0f, 310.0f}, TileType::WalkableRoad, 1.35f); // 18

    connectNodes(spawnLeft, roadL1);
    connectNodes(roadL1, roadL2);
    connectNodes(roadL2, centerEntry);
    connectNodes(spawnRight, roadR1);
    connectNodes(roadR1, roadR2);
    connectNodes(roadR2, centerEntry);

    connectNodes(centerEntry, curbGap);
    connectNodes(curbGap, walk1);
    connectNodes(walk1, walk2);
    connectNodes(walk2, walk3);
    connectNodes(walk3, walk4);
    connectNodes(walk4, gateGoal);

    connectNodes(walk1, brickL1);
    connectNodes(brickL1, brickL2);
    connectNodes(brickL2, brickL3);
    connectNodes(brickL3, walk4);

    connectNodes(walk1, brickR1);
    connectNodes(brickR1, brickR2);
    connectNodes(brickR2, brickR3);
    connectNodes(brickR3, walk4);

    spawnVertices_.push_back(spawnLeft);
    spawnVertices_.push_back(spawnRight);
    objectiveVertex_ = gateGoal;
    blockedMask_ = dsa::DynamicSafeArray<bool>(navGraph_.getVertexCount(), false);
}

void GridMap::buildStage2GraphAndPads() {
    generatorPos_ = {340.0f, 485.0f};

    // 14 diamond build pads matching map_02_campus_courtyard.png
    addPad({495.0f, 420.0f});
    addPad({715.0f, 360.0f});
    addPad({715.0f, 480.0f});
    addPad({715.0f, 610.0f});
    addPad({600.0f, 745.0f});
    addPad({715.0f, 745.0f});
    addPad({715.0f, 855.0f});

    addPad({875.0f, 130.0f});
    addPad({1045.0f, 130.0f});
    addPad({1225.0f, 225.0f});

    addPad({1225.0f, 405.0f});
    addPad({1225.0f, 535.0f});
    addPad({1225.0f, 670.0f});
    addPad({1225.0f, 810.0f});

    auto addNode = [&](Vector2 pos, TileType terrain, float w) -> unsigned int {
        const unsigned int id = navGraph_.getVertexCount();
        return navGraph_.addVertex(TileNode{id, pos, terrain, w});
    };

    // Spawns & Objective strictly on breached gates, tuff-paver plaza, and brick corridors
    const unsigned int spawnGateMain  = addNode({960.0f, 1055.0f}, TileType::WalkableRoad, 1.0f);  // 0
    const unsigned int spawnGateLeft  = addNode({670.0f, 1055.0f}, TileType::WalkableRoad, 1.0f);  // 1
    const unsigned int spawnArchRight = addNode({1890.0f, 235.0f}, TileType::WalkableRoad, 1.0f);  // 2

    const unsigned int plaza1         = addNode({960.0f, 895.0f},  TileType::WalkableRoad, 1.0f);  // 3
    const unsigned int plaza2         = addNode({960.0f, 680.0f},  TileType::WalkableRoad, 1.0f);  // 4
    const unsigned int plaza3         = addNode({960.0f, 460.0f},  TileType::WalkableRoad, 1.0f);  // 5
    const unsigned int plazaCross     = addNode({960.0f, 235.0f},  TileType::WalkableRoad, 1.0f);  // 6

    const unsigned int topCorridorMid = addNode({720.0f, 235.0f},  TileType::WalkableRoad, 1.0f);  // 7
    const unsigned int csStairsGoal   = addNode({465.0f, 215.0f},  TileType::WalkableRoad, 1.0f);  // 8

    // Top-right corridor straight through iron arch & south of sandbag bunker
    const unsigned int archEntry      = addNode({1575.0f, 238.0f}, TileType::WalkableRoad, 1.0f);  // 9
    const unsigned int topRightMid    = addNode({1355.0f, 248.0f}, TileType::WalkableRoad, 1.0f);  // 10

    // Left gate entry onto vertical tan sidewalk strip (clears barbed wire wall & curbs)
    const unsigned int leftGateEntry  = addNode({670.0f, 892.0f},  TileType::WalkableRoad, 1.2f);  // 11
    const unsigned int sideStripBot   = addNode({790.0f, 885.0f},  TileType::WalkableRoad, 1.2f);  // 12
    const unsigned int sideStripMid   = addNode({790.0f, 610.0f},  TileType::WalkableRoad, 1.2f);  // 13
    const unsigned int sideStripTop   = addNode({790.0f, 370.0f},  TileType::WalkableRoad, 1.2f);  // 14
    const unsigned int sideStripJoin  = addNode({790.0f, 235.0f},  TileType::WalkableRoad, 1.2f);  // 15

    // Parallel inner-plaza lanes inside central tuff-paver plaza (x = 840..1090, clear of hedges)
    const unsigned int plazaL1        = addNode({900.0f, 760.0f},  TileType::WalkableRoad, 1.35f); // 16
    const unsigned int plazaL2        = addNode({900.0f, 560.0f},  TileType::WalkableRoad, 1.35f); // 17
    const unsigned int plazaL3        = addNode({900.0f, 360.0f},  TileType::WalkableRoad, 1.35f); // 18

    const unsigned int plazaR1        = addNode({1025.0f, 760.0f}, TileType::WalkableRoad, 1.35f); // 19
    const unsigned int plazaR2        = addNode({1025.0f, 560.0f}, TileType::WalkableRoad, 1.35f); // 20
    const unsigned int plazaR3        = addNode({1025.0f, 360.0f}, TileType::WalkableRoad, 1.35f); // 21

    connectNodes(spawnGateMain, plaza1);
    connectNodes(plaza1, plaza2);
    connectNodes(plaza2, plaza3);
    connectNodes(plaza3, plazaCross);
    connectNodes(plazaCross, sideStripJoin);
    connectNodes(sideStripJoin, topCorridorMid);
    connectNodes(topCorridorMid, csStairsGoal);

    connectNodes(plaza1, plazaL1);
    connectNodes(plazaL1, plazaL2);
    connectNodes(plazaL2, plazaL3);
    connectNodes(plazaL3, plazaCross);

    connectNodes(plaza1, plazaR1);
    connectNodes(plazaR1, plazaR2);
    connectNodes(plazaR2, plazaR3);
    connectNodes(plazaR3, plazaCross);

    connectNodes(spawnGateLeft, leftGateEntry);
    connectNodes(leftGateEntry, sideStripBot);
    connectNodes(sideStripBot, sideStripMid);
    connectNodes(sideStripMid, sideStripTop);
    connectNodes(sideStripTop, sideStripJoin);

    connectNodes(spawnArchRight, archEntry);
    connectNodes(archEntry, topRightMid);
    connectNodes(topRightMid, plazaCross);

    spawnVertices_.push_back(spawnGateMain);
    spawnVertices_.push_back(spawnGateLeft);
    spawnVertices_.push_back(spawnArchRight);
    objectiveVertex_ = csStairsGoal;
    blockedMask_ = dsa::DynamicSafeArray<bool>(navGraph_.getVertexCount(), false);

    // Candidate barricade cells: mandatory bridges (plazaCross, sideStripMid) exercise
    // recursive backtracking rollbacks before placing 2 safe barricades on plaza2 & plazaL2.
    barricadeCandidates_.push_back(plazaCross);
    barricadeCandidates_.push_back(plaza2);
    barricadeCandidates_.push_back(sideStripMid);
    barricadeCandidates_.push_back(plazaL2);

    // Place 2 campus barricades guaranteed not to seal off any of the 3 spawns
    (void)placeBarricades(2);
}

int GridMap::findHoveredPad(Vector2 virtualMouse) const {
    for (unsigned int i = 0; i < towerPads_.getSize(); ++i) {
        const TowerPad& pad = towerPads_[i];
        if (distBetween(virtualMouse, pad.center) <= pad.hitRadius) {
            return pad.padId;
        }
    }
    return -1;
}

TowerPad* GridMap::getPad(int padId) {
    if (padId < 0 || static_cast<unsigned int>(padId) >= towerPads_.getSize()) {
        return nullptr;
    }
    return &towerPads_[static_cast<unsigned int>(padId)];
}

const TowerPad* GridMap::getPad(int padId) const {
    if (padId < 0 || static_cast<unsigned int>(padId) >= towerPads_.getSize()) {
        return nullptr;
    }
    return &towerPads_[static_cast<unsigned int>(padId)];
}

dsa::DynamicSafeArray<unsigned int> GridMap::computePathBFS(unsigned int startVertex) const {
    return dsa::algorithms::bfsShortestPath(navGraph_, blockedMask_, startVertex, objectiveVertex_);
}

dsa::DynamicSafeArray<unsigned int> GridMap::computePathDijkstra(unsigned int startVertex) const {
    return dsa::algorithms::dijkstraShortestPath(navGraph_, blockedMask_, startVertex, objectiveVertex_);
}

dsa::DynamicSafeArray<Vector2> GridMap::extractWaypoints(const dsa::DynamicSafeArray<unsigned int>& path) const {
    dsa::DynamicSafeArray<Vector2> waypoints;
    for (unsigned int i = 0; i < path.getSize(); ++i) {
        const unsigned int v = path[i];
        if (v < navGraph_.getVertexCount()) {
            waypoints.push_back(navGraph_.getVertex(v).worldPos);
        }
    }
    return waypoints;
}

void GridMap::resetSlowZones() {
    const unsigned int n = navGraph_.getVertexCount();
    for (unsigned int u = 0; u < n; ++u) {
        const TileNode& nu = navGraph_.getVertex(u);
        const auto& neighbors = navGraph_.getNeighbors(u);
        for (unsigned int i = 0; i < neighbors.getSize(); ++i) {
            const unsigned int v = neighbors[i].to;
            const TileNode& nv = navGraph_.getVertex(v);
            navGraph_.setEdgeWeight(u, v, std::max(nu.baseWeight, nv.baseWeight));
        }
    }
    hasSlowZones_ = false;
}

void GridMap::applySlowZone(Vector2 center, float radius, float slowWeight) {
    const unsigned int n = navGraph_.getVertexCount();
    for (unsigned int u = 0; u < n; ++u) {
        const TileNode& nu = navGraph_.getVertex(u);
        const auto& neighbors = navGraph_.getNeighbors(u);
        for (unsigned int i = 0; i < neighbors.getSize(); ++i) {
            const unsigned int v = neighbors[i].to;
            const TileNode& nv = navGraph_.getVertex(v);
            if (distBetween(center, nu.worldPos) <= radius || distBetween(center, nv.worldPos) <= radius) {
                const float updated = std::max(slowWeight, neighbors[i].weight);
                navGraph_.setEdgeWeight(u, v, updated);
                hasSlowZones_ = true;
            }
        }
    }
}

bool GridMap::placeBarricades(unsigned int count) {
    if (barricadeCandidates_.empty() || spawnVertices_.empty()) {
        return false;
    }
    return dsa::algorithms::placeBarricadesBacktrack(
        navGraph_,
        barricadeCandidates_,
        blockedMask_,
        spawnVertices_,
        objectiveVertex_,
        count
    );
}

void GridMap::render(int hoveredPadId) const {
    if (backgroundTexture_.id != 0) {
        const Rectangle src{
            0.0f,
            0.0f,
            static_cast<float>(backgroundTexture_.width),
            static_cast<float>(backgroundTexture_.height)
        };
        const Rectangle dest{0.0f, 0.0f, game::ui::Viewport::kWidthF, game::ui::Viewport::kHeightF};
        DrawTexturePro(backgroundTexture_, src, dest, {0.0f, 0.0f}, 0.0f, WHITE);
    } else {
        ClearBackground({38, 62, 42, 255});
    }

    // Subtle path indicator for procedural backtracked barricades in Stage 2
    for (unsigned int i = 0; i < blockedMask_.getSize(); ++i) {
        if (!blockedMask_[i]) {
            continue;
        }
        const Vector2 p = navGraph_.getVertex(i).worldPos;
        DrawRectangleRounded({p.x - 36.0f, p.y - 18.0f, 72.0f, 36.0f}, 0.25f, 6, {62, 45, 34, 240});
        DrawRectangleRoundedLinesEx({p.x - 36.0f, p.y - 18.0f, 72.0f, 36.0f}, 0.25f, 6, 3.0f, {230, 175, 45, 255});
        DrawLineEx({p.x - 24.0f, p.y - 10.0f}, {p.x + 24.0f, p.y + 10.0f}, 4.0f, {220, 75, 45, 230});
        DrawLineEx({p.x - 24.0f, p.y + 10.0f}, {p.x + 24.0f, p.y - 10.0f}, 4.0f, {220, 75, 45, 230});
    }

    // Generator power-grid beacon ring
    DrawCircleLines(static_cast<int>(generatorPos_.x), static_cast<int>(generatorPos_.y), 46.0f, {255, 209, 59, 195});

    // Tower placement pad feedback rings
    for (unsigned int i = 0; i < towerPads_.getSize(); ++i) {
        const TowerPad& pad = towerPads_[i];
        if (!pad.occupied) {
            const bool isHovered = (pad.padId == hoveredPadId);
            if (isHovered) {
                DrawCircleV(pad.center, 44.0f, {45, 170, 226, 65});
                DrawCircleLines(static_cast<int>(pad.center.x), static_cast<int>(pad.center.y), 44.0f, {255, 209, 59, 240});
            } else {
                DrawCircleLines(static_cast<int>(pad.center.x), static_cast<int>(pad.center.y), 36.0f, {255, 255, 255, 70});
            }
        }
    }
}

} // namespace game::systems
