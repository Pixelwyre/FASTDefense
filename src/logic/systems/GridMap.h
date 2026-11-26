#pragma once

#include "logic/dsa/structures/DynamicSafeArray.h"
#include "logic/dsa/structures/Graph.h"
#include "raylib.h"

namespace game::entities {
class Tower;
}

namespace game::systems {

/**
 * @brief Playable campus stages in FAST Defense (2-stage campaign).
 */
enum class StageId {
    Stage1Gate,    ///< NUCES-FAST Karachi Main Gate exterior (16 tower pads).
    Stage2Campus   ///< Inner Campus Courtyard toward CS Building stairs (12 tower pads).
};

/**
 * @brief Terrain traversal categories governing BFS vs. Dijkstra edge weights.
 */
enum class TileType {
    WalkableRoad,     ///< Paved road/walkway (uniform traversal weight 1.0f).
    WalkableGrass,    ///< Rough grass/dirt terrain (traversal weight 3.0f).
    SlowZone,         ///< Tile inside an Ice Tower radius (traversal weight 5.0f).
    BlockedObstacle   ///< Impassable barricade or campus structure.
};

/**
 * @brief Logical waypoint vertex stored inside the navigation graph.
 */
struct TileNode {
    unsigned int id{0};
    Vector2 worldPos{0.0f, 0.0f};
    TileType terrain{TileType::WalkableRoad};
    float baseWeight{1.0f};
};

/**
 * @brief Fixed diamond build pad descriptor mapped to 1920x1080 virtual coordinates.
 */
struct TowerPad {
    int padId{0};
    Vector2 center{0.0f, 0.0f};
    float hitRadius{48.0f};
    bool occupied{false};
    game::entities::Tower* tower{nullptr};
};

/**
 * @brief Manages stage backgrounds, diamond tower pads, navigation graph, and BFS/Dijkstra/backtracking routing.
 */
class GridMap {
public:
    GridMap() = default;
    ~GridMap();

    /**
     * @brief Loads the stage background texture, generator anchor, tower pads, and navigation graph.
     * @param stage Target stage identifier (Stage1Gate or Stage2Campus).
     */
    void loadStage(StageId stage);

    /**
     * @brief Releases the stage background texture and resets grid state.
     */
    void unload();

    /**
     * @brief Renders the stage map texture, tower pads, and generator marker.
     */
    void render() const;

    /**
     * @brief Finds the index of the tower pad under @p virtualMouse, or -1 if none.
     * @param virtualMouse Cursor position in 1920x1080 space.
     * @return Zero-based pad index or -1.
     */
    int findHoveredPad(Vector2 virtualMouse) const;

    /**
     * @brief Returns a pointer to pad @p padId, or nullptr if out of range.
     * @param padId Pad identifier.
     * @return Mutable pointer to TowerPad or nullptr.
     */
    TowerPad* getPad(int padId);
    const TowerPad* getPad(int padId) const;

    /**
     * @brief Computes an unweighted shortest path via BFS from @p startVertex to the stage objective.
     * @param startVertex Starting spawn or tile vertex ID.
     * @return Ordered array of waypoint vertex IDs (empty if unreachable).
     */
    dsa::DynamicSafeArray<unsigned int> computePathBFS(unsigned int startVertex) const;

    /**
     * @brief Computes a minimum-cost weighted path via Dijkstra from @p startVertex to the stage objective.
     * @param startVertex Starting spawn or tile vertex ID.
     * @return Ordered array of waypoint vertex IDs (empty if unreachable).
     */
    dsa::DynamicSafeArray<unsigned int> computePathDijkstra(unsigned int startVertex) const;

    /**
     * @brief Raises graph edge weights within an Ice Tower's radius to trigger Dijkstra rerouting.
     * @param center Tower center coordinate.
     * @param radius Effect radius in pixels.
     * @param slowWeight New edge traversal weight inside the slow zone.
     */
    void applySlowZone(Vector2 center, float radius, float slowWeight = 5.0f);

    /**
     * @brief Places @p count barricades via recursive backtracking without sealing off any spawn path.
     * @param count Number of barricades to place.
     * @return true if @p count valid barricades were placed, false otherwise.
     */
    bool placeBarricades(unsigned int count);

    StageId getCurrentStage() const { return currentStage_; }
    Vector2 getGeneratorPosition() const { return generatorPos_; }
    unsigned int getObjectiveVertex() const { return objectiveVertex_; }
    const dsa::DynamicSafeArray<unsigned int>& getSpawnVertices() const { return spawnVertices_; }
    const dsa::DynamicSafeArray<TowerPad>& getTowerPads() const { return towerPads_; }
    const dsa::Graph<TileNode>& getNavGraph() const { return navGraph_; }

private:
    StageId currentStage_{StageId::Stage1Gate};
    Texture2D backgroundTexture_{};
    dsa::Graph<TileNode> navGraph_{false};
    dsa::DynamicSafeArray<bool> blockedMask_{};
    dsa::DynamicSafeArray<TowerPad> towerPads_{};
    dsa::DynamicSafeArray<unsigned int> spawnVertices_{};
    unsigned int objectiveVertex_{0};
    Vector2 generatorPos_{0.0f, 0.0f};
};

} // namespace game::systems
