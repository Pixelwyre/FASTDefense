#pragma once

#include "logic/dsa/structures/DynamicSafeArray.h"
#include "logic/dsa/structures/Graph.h"
#include "raylib.h"

namespace game::systems {

/**
 * @brief Node inside the Power Grid MST (Vertex 0 is always the Power Generator).
 */
struct PowerNode {
    unsigned int nodeId{0};
    int padId{-1};
    Vector2 position{0.0f, 0.0f};
    bool isGenerator{false};
};

/**
 * @brief Selected cable link belonging to the acyclic Minimum Spanning Tree.
 */
struct PowerWire {
    unsigned int fromNode{0};
    unsigned int toNode{0};
    Vector2 startPos{0.0f, 0.0f};
    Vector2 endPos{0.0f, 0.0f};
    float length{0.0f};
};

/**
 * @brief Live hover calculation showing nearest powered parent, cable surcharge, and total cost.
 */
struct WireCostPreview {
    bool valid{false};
    unsigned int nearestNodeId{0};
    Vector2 nearestNodePos{0.0f, 0.0f};
    float minDistance{0.0f};
    int wireSurcharge{0};
    int totalCost{0};
};

/**
 * @brief Manages the stage Power Grid using Graph + Prim's MST to minimize cable length and surcharge.
 */
class PowerGrid {
public:
    PowerGrid() = default;
    ~PowerGrid() = default;

    /**
     * @brief Initializes the power network rooted at the stage's Power Generator (Vertex 0).
     * @param generatorPos Generator coordinate in 1920x1080 space.
     * @param wireCostPerPixel Gold surcharge multiplier per pixel of cable length.
     */
    void init(Vector2 generatorPos, float wireCostPerPixel = 0.15f);

    /**
     * @brief Clears all powered tower nodes and MST wires between stage transitions.
     */
    void clear();

    /**
     * @brief Computes the minimum Euclidean cable connection from @p candidatePos to any powered node.
     * @param candidatePos Target build pad coordinate.
     * @param baseTowerCost Base gold price of the selected tower archetype.
     * @return WireCostPreview containing nearest powered node, distance, surcharge, and total cost.
     */
    WireCostPreview previewPlacement(Vector2 candidatePos, int baseTowerCost) const;

    /**
     * @brief Registers a newly built tower in the power graph and rebuilds the Prim's MST wire tree.
     * @param padId Occupied GridMap pad ID.
     * @param padPos Pad center position.
     * @return Newly assigned vertex ID inside @c powerGraph_.
     */
    unsigned int addTowerNode(int padId, Vector2 padPos);

    /**
     * @brief Removes the most recently added tower node (used by Stack Undo) and rebuilds the MST.
     */
    void removeLastTowerNode();

    /**
     * @brief Recomputes the acyclic cable tree rooted at Generator Vertex 0 using Prim's MST.
     */
    void rebuildMST();

    /**
     * @brief Renders active MST power cables using layered dark outline and glowing core lines.
     */
    void renderWires() const;

    /**
     * @brief Renders a live candidate wire preview from the nearest powered node to @p candidatePos.
     * @param candidatePos Hovered pad center coordinate.
     * @param affordable True if the player has enough gold for base cost + wire surcharge.
     */
    void renderPreviewWire(Vector2 candidatePos, bool affordable) const;

    float getTotalWireLength() const { return totalWireLength_; }
    const dsa::DynamicSafeArray<PowerWire>& getActiveWires() const { return activeWires_; }

private:
    dsa::Graph<PowerNode> powerGraph_{false};
    dsa::DynamicSafeArray<PowerWire> activeWires_{};
    float wireCostPerPixel_{0.15f};
    float totalWireLength_{0.0f};
};

} // namespace game::systems
