#include "logic/systems/GridMap.h"

#include "logic/dsa/algorithms/Algos.h"
#include "ui/Viewport.h"

#include <algorithm>
#include <cmath>
#include <cstdio>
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

void GridMap::addPad(Vector2 center, bool isSpecial, int bonusCost, float rangeMult, float speedMult) {
    const int id = static_cast<int>(towerPads_.getSize());
    towerPads_.push_back(TowerPad{id, center, 50.0f, false, nullptr, isSpecial, bonusCost, rangeMult, speedMult});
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
    // Farther outer-column plates ({615, 445} & {1315, 445}) are Special Plates (+$60, +35% range & speed)
    addPad({720.0f, 275.0f});
    addPad({715.0f, 375.0f});
    addPad({615.0f, 445.0f}, true, 60, 1.35f, 1.35f);
    addPad({715.0f, 515.0f});
    addPad({715.0f, 650.0f});

    addPad({1205.0f, 375.0f});
    addPad({1315.0f, 445.0f}, true, 60, 1.35f, 1.35f);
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
    const unsigned int brickL1     = addNode({895.0f, 610.0f},  TileType::WalkableRoad, 1.0f);  // 13
    const unsigned int brickL2     = addNode({895.0f, 460.0f},  TileType::WalkableRoad, 1.0f);  // 14
    const unsigned int brickL3     = addNode({895.0f, 310.0f},  TileType::WalkableRoad, 1.0f);  // 15

    const unsigned int brickR1     = addNode({1025.0f, 610.0f}, TileType::WalkableRoad, 1.0f);  // 16
    const unsigned int brickR2     = addNode({1025.0f, 460.0f}, TileType::WalkableRoad, 1.0f);  // 17
    const unsigned int brickR3     = addNode({1025.0f, 310.0f}, TileType::WalkableRoad, 1.0f);  // 18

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

    // Single entrance path ONLY: bottom breached double gate -> wide tuff-paver plaza -> CS Building stairs
    // Three parallel lanes across the tuff-paver plaza keep Dijkstra rerouting & barricades active cleanly.
    const unsigned int spawnGateMain  = addNode({960.0f, 1055.0f}, TileType::WalkableRoad, 1.0f);  // 0
    const unsigned int plaza1         = addNode({960.0f, 895.0f},  TileType::WalkableRoad, 1.0f);  // 1

    const unsigned int plaza2         = addNode({960.0f, 680.0f},  TileType::WalkableRoad, 1.0f);  // 2
    const unsigned int plaza3         = addNode({960.0f, 460.0f},  TileType::WalkableRoad, 1.0f);  // 3

    const unsigned int plazaL1        = addNode({895.0f, 760.0f},  TileType::WalkableRoad, 1.0f);  // 4
    const unsigned int plazaL2        = addNode({895.0f, 560.0f},  TileType::WalkableRoad, 1.0f);  // 5
    const unsigned int plazaL3        = addNode({895.0f, 360.0f},  TileType::WalkableRoad, 1.0f);  // 6

    const unsigned int plazaR1        = addNode({1025.0f, 760.0f}, TileType::WalkableRoad, 1.0f);  // 7
    const unsigned int plazaR2        = addNode({1025.0f, 560.0f}, TileType::WalkableRoad, 1.0f);  // 8
    const unsigned int plazaR3        = addNode({1025.0f, 360.0f}, TileType::WalkableRoad, 1.0f);  // 9

    const unsigned int plazaCross     = addNode({960.0f, 235.0f},  TileType::WalkableRoad, 1.0f);  // 10
    const unsigned int topCorridorMid = addNode({720.0f, 235.0f},  TileType::WalkableRoad, 1.0f);  // 11
    const unsigned int csStairsGoal   = addNode({465.0f, 215.0f},  TileType::WalkableRoad, 1.0f);  // 12

    connectNodes(spawnGateMain, plaza1);
    connectNodes(plaza1, plaza2);
    connectNodes(plaza2, plaza3);
    connectNodes(plaza3, plazaCross);
    connectNodes(plazaCross, topCorridorMid);
    connectNodes(topCorridorMid, csStairsGoal);

    connectNodes(plaza1, plazaL1);
    connectNodes(plazaL1, plazaL2);
    connectNodes(plazaL2, plazaL3);
    connectNodes(plazaL3, plazaCross);

    connectNodes(plaza1, plazaR1);
    connectNodes(plazaR1, plazaR2);
    connectNodes(plazaR2, plazaR3);
    connectNodes(plazaR3, plazaCross);

    spawnVertices_.push_back(spawnGateMain);
    objectiveVertex_ = csStairsGoal;
    blockedMask_ = dsa::DynamicSafeArray<bool>(navGraph_.getVertexCount(), false);

    // Candidate barricade cells: mandatory bridge (plazaCross) exercises recursive
    // backtracking rollback before placing 2 stylized roadblocks on plaza2 & plazaL2,
    // leaving plazaR1->R2->R3 wide open on the tuff-paver plaza.
    barricadeCandidates_.push_back(plazaCross);
    barricadeCandidates_.push_back(plaza2);
    barricadeCandidates_.push_back(plazaL2);
    barricadeCandidates_.push_back(plazaR2);

    // Place 2 campus barricades guaranteed not to seal off the path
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

void GridMap::applySlowZone(Vector2 center, float radiusX, float radiusY, float slowWeight) {
    if (radiusX <= 0.0f || radiusY <= 0.0f) {
        return;
    }
    auto inEllipse = [&](Vector2 pt) -> bool {
        const float nx = (pt.x - center.x) / radiusX;
        const float ny = (pt.y - center.y) / radiusY;
        return (nx * nx + ny * ny) <= 1.0f;
    };

    const unsigned int n = navGraph_.getVertexCount();
    for (unsigned int u = 0; u < n; ++u) {
        const TileNode& nu = navGraph_.getVertex(u);
        const auto& neighbors = navGraph_.getNeighbors(u);
        for (unsigned int i = 0; i < neighbors.getSize(); ++i) {
            const unsigned int v = neighbors[i].to;
            const TileNode& nv = navGraph_.getVertex(v);
            if (inEllipse(nu.worldPos) || inEllipse(nv.worldPos)) {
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

    // Stylized yellow/black hazard roadblock barricades for procedural backtracked obstacles in Stage 2
    for (unsigned int i = 0; i < blockedMask_.getSize(); ++i) {
        if (!blockedMask_[i]) {
            continue;
        }
        const Vector2 p = navGraph_.getVertex(i).worldPos;
        // Soft ground shadow
        DrawEllipse(static_cast<int>(p.x), static_cast<int>(p.y + 14.0f), 36.0f, 11.0f, {14, 16, 20, 120});
        // Steel stand legs
        DrawRectangle(static_cast<int>(p.x - 24.0f), static_cast<int>(p.y - 2.0f), 7, 17, {45, 50, 58, 255});
        DrawRectangle(static_cast<int>(p.x + 17.0f), static_cast<int>(p.y - 2.0f), 7, 17, {45, 50, 58, 255});
        // Hazard beam + diagonal dark stripes
        const Rectangle beam{p.x - 32.0f, p.y - 16.0f, 64.0f, 18.0f};
        DrawRectangleRec(beam, {236, 184, 38, 255});
        for (int s = -24; s <= 24; s += 16) {
            const float x0 = p.x + static_cast<float>(s);
            DrawLineEx({x0 - 4.0f, p.y + 1.0f}, {x0 + 6.0f, p.y - 15.0f}, 6.0f, {32, 34, 40, 255});
        }
        DrawRectangleLinesEx(beam, 2.5f, {28, 24, 20, 255});
        DrawLineEx({beam.x + 2.0f, beam.y + 2.5f}, {beam.x + beam.width - 2.0f, beam.y + 2.5f}, 2.0f, {255, 232, 130, 190});
    }

    // Generator power-grid beacon ring
    DrawCircleLines(static_cast<int>(generatorPos_.x), static_cast<int>(generatorPos_.y), 46.0f, {255, 209, 59, 195});

    // Tower placement pad feedback rings (Special Plates highlighted in bright gold)
    for (unsigned int i = 0; i < towerPads_.getSize(); ++i) {
        const TowerPad& pad = towerPads_[i];
        if (!pad.occupied) {
            const bool isHovered = (pad.padId == hoveredPadId);
            if (isHovered) {
                DrawCircleV(pad.center, 44.0f, pad.isSpecial ? Color{255, 200, 45, 85} : Color{45, 170, 226, 65});
                DrawCircleLines(static_cast<int>(pad.center.x), static_cast<int>(pad.center.y), 44.0f, {255, 209, 59, 245});
            } else if (pad.isSpecial) {
                DrawCircleV(pad.center, 39.0f, {255, 190, 40, 34});
                DrawCircleLines(static_cast<int>(pad.center.x), static_cast<int>(pad.center.y), 39.0f, {255, 209, 59, 215});
                DrawCircleLines(static_cast<int>(pad.center.x), static_cast<int>(pad.center.y), 43.0f, {255, 232, 120, 130});
            } else {
                DrawCircleLines(static_cast<int>(pad.center.x), static_cast<int>(pad.center.y), 36.0f, {255, 255, 255, 70});
            }
        }
    }
}

void GridMap::renderObjectiveHealthBar(int currentLives, int maxLives, float damageFlashTimer, const Font& font) const {
    const int clampedLives = std::max(0, currentLives);
    const int safeMax = std::max(1, maxLives);
    const float ratio = std::clamp(static_cast<float>(clampedLives) / static_cast<float>(safeMax), 0.0f, 1.0f);

    const bool isGate = (currentStage_ == StageId::Stage1Gate);
    const Rectangle box = isGate
                              ? Rectangle{846.0f, 44.0f, 228.0f, 32.0f}
                              : Rectangle{345.0f, 92.0f, 224.0f, 32.0f};

    const bool flashing = (damageFlashTimer > 0.0f);
    const Color borderCol = flashing ? Color{255, 95, 80, 255} : Color{225, 195, 115, 240};
    const Color fillCol = (ratio > 0.55f)
                              ? Color{64, 212, 98, 255}
                              : (ratio > 0.25f ? Color{245, 185, 50, 255} : Color{235, 62, 52, 255});

    // Drop shadow anchored onto building facade
    DrawRectangleRounded({box.x + 2.0f, box.y + 4.0f, box.width, box.height}, 0.28f, 6, {8, 10, 14, 165});
    DrawRectangleRounded(box, 0.28f, 6, {18, 22, 30, 232});

    const float padX = 4.0f;
    const float padY = 4.0f;
    const float innerW = (box.width - padX * 2.0f) * ratio;
    const float innerH = box.height - padY * 2.0f;
    if (innerW > 1.0f) {
        DrawRectangleRounded({box.x + padX, box.y + padY, innerW, innerH}, 0.22f, 4, fillCol);
        DrawRectangle(
            static_cast<int>(box.x + padX + 2.0f),
            static_cast<int>(box.y + padY + 1.0f),
            std::max(1, static_cast<int>(innerW - 4.0f)),
            4,
            {255, 255, 255, 80}
        );
    }

    DrawRectangleRoundedLinesEx(box, 0.28f, 6, flashing ? 3.0f : 2.2f, borderCol);

    char hpLabel[48];
    std::snprintf(hpLabel, sizeof(hpLabel), "%s %d/%d", isGate ? "MAIN GATE" : "CS BLDG", clampedLives, safeMax);
    const Vector2 textSize = MeasureTextEx(font, hpLabel, 17.0f, 1.1f);
    const Vector2 textPos{box.x + (box.width - textSize.x) * 0.5f, box.y + (box.height - textSize.y) * 0.5f - 0.5f};
    DrawTextEx(font, hpLabel, {textPos.x + 1.5f, textPos.y + 1.5f}, 17.0f, 1.1f, {10, 12, 16, 230});
    DrawTextEx(font, hpLabel, textPos, 17.0f, 1.1f, {255, 250, 235, 255});
}

} // namespace game::systems
