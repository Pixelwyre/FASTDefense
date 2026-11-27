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
    Stage1Gate,    ///< NUCES-FAST Karachi Main Gate exterior (15 tower pads).
    Stage2Campus   ///< Inner Campus Courtyard toward CS Building stairs (14 tower pads).
};

/**
 * @brief Terrain traversal categories governing BFS vs. Dijkstra edge weights.
 */
enum class TileType {
    WalkableRoad,     ///< Paved road/walkway (uniform traversal weight 1.0f).
    WalkableGrass,    ///< Rough grass/dirt terrain (traversal weight 2.4f - 3.0f).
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
    float hitRadius{50.0f};
    bool occupied{false};
    game::entities::Tower* tower{nullptr};
    bool isSpecial{false};
    int bonusCost{0};
    float rangeMultiplier{1.0f};
    float attackSpeedMultiplier{1.0f};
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
     * @brief Renders the stage map texture, barricades, tower pads, and generator marker.
     * @param hoveredPadId Pad ID currently under the cursor (-1 if none).
     */
    void render(int hoveredPadId = -1) const;

    /**
     * @brief Draws the diegetic Gate (Stage 1) or CS Building (Stage 2) health bar on the structure itself.
     */
    void renderObjectiveHealthBar(int currentLives, int maxLives, float damageFlashTimer, const Font& font) const;

    /**
     * @brief Finds the index of the tower pad under @p virtualMouse, or -1 if none.
     * @param virtualMouse Cursor position in 1920x1080 space.
     * @return Zero-based pad index or -1.
     */
    int findHoveredPad(Vector2 virtualMouse) const;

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
     * @brief Converts a sequence of vertex IDs into world coordinates for enemy movement.
     * @param path Ordered vertex ID sequence from computePathBFS / computePathDijkstra.
     * @return Matching world coordinates in 1920x1080 space.
     */
    dsa::DynamicSafeArray<Vector2> extractWaypoints(const dsa::DynamicSafeArray<unsigned int>& path) const;

    /**
     * @brief Resets all navigation edge weights back to their base terrain costs.
     */
    void resetSlowZones();

    /**
     * @brief Raises graph edge weights within an Ice Tower's elliptical radius to trigger Dijkstra rerouting.
     * @param center Tower center coordinate.
     * @param radiusX Horizontal oval radius in pixels.
     * @param radiusY Vertical oval radius in pixels.
     * @param slowWeight New edge traversal weight inside the slow zone.
     */
    void applySlowZone(Vector2 center, float radiusX, float radiusY, float slowWeight = 5.0f);

    /**
     * @brief Places @p count barricades via recursive backtracking without sealing off any spawn path.
     * @param count Number of barricades to place.
     * @return true if @p count valid barricades were placed, false otherwise.
     */
    bool placeBarricades(unsigned int count);

    StageId getCurrentStage() const { return currentStage_; }
    Vector2 getGeneratorPosition() const { return generatorPos_; }
    unsigned int getObjectiveVertex() const { return objectiveVertex_; }
    bool hasSlowZones() const { return hasSlowZones_; }
    bool isVertexBlocked(unsigned int vertexId) const {
        return vertexId < blockedMask_.getSize() ? blockedMask_[vertexId] : false;
    }
    const dsa::DynamicSafeArray<unsigned int>& getSpawnVertices() const { return spawnVertices_; }
    const dsa::DynamicSafeArray<TowerPad>& getTowerPads() const { return towerPads_; }
    const dsa::Graph<TileNode>& getNavGraph() const { return navGraph_; }

private:
    static Texture2D loadMapTexture(const char* relativePath);
    void buildStage1GraphAndPads();
    void buildStage2GraphAndPads();
    void addPad(Vector2 center, bool isSpecial = false, int bonusCost = 0, float rangeMult = 1.0f, float speedMult = 1.0f);
    void connectNodes(unsigned int a, unsigned int b);

    StageId currentStage_{StageId::Stage1Gate};
    Texture2D backgroundTexture_{};
    dsa::Graph<TileNode> navGraph_{false};
    dsa::DynamicSafeArray<bool> blockedMask_{};
    dsa::DynamicSafeArray<unsigned int> barricadeCandidates_{};
    dsa::DynamicSafeArray<TowerPad> towerPads_{};
    dsa::DynamicSafeArray<unsigned int> spawnVertices_{};
    unsigned int objectiveVertex_{0};
    Vector2 generatorPos_{0.0f, 0.0f};
    bool hasSlowZones_{false};
};

} // namespace game::systems
