#include "logic/systems/PowerGrid.h"

#include "logic/dsa/algorithms/Algos.h"

#include <cmath>
#include <limits>

namespace game::systems {
namespace {

float euclideanDistance(Vector2 a, Vector2 b) {
    const float dx = b.x - a.x;
    const float dy = b.y - a.y;
    return std::sqrt(dx * dx + dy * dy);
}

} // namespace

void PowerGrid::init(Vector2 generatorPos, float wireCostPerPixel) {
    clear();
    wireCostPerPixel_ = wireCostPerPixel;

    PowerNode gen{};
    gen.nodeId = 0;
    gen.padId = -1;
    gen.position = generatorPos;
    gen.isGenerator = true;
    powerGraph_.addVertex(gen);
}

void PowerGrid::clear() {
    powerGraph_.clear();
    activeWires_.clear();
    totalWireLength_ = 0.0f;
}

WireCostPreview PowerGrid::previewPlacement(Vector2 candidatePos, int baseTowerCost) const {
    WireCostPreview preview{};
    const unsigned int count = powerGraph_.getVertexCount();
    if (count == 0) {
        preview.valid = false;
        preview.totalCost = baseTowerCost;
        return preview;
    }

    float minDist = std::numeric_limits<float>::infinity();
    unsigned int bestNode = 0;
    Vector2 bestPos = powerGraph_.getVertex(0).position;

    for (unsigned int i = 0; i < count; ++i) {
        const PowerNode& node = powerGraph_.getVertex(i);
        const float d = euclideanDistance(candidatePos, node.position);
        if (d < minDist) {
            minDist = d;
            bestNode = i;
            bestPos = node.position;
        }
    }

    preview.valid = true;
    preview.nearestNodeId = bestNode;
    preview.nearestNodePos = bestPos;
    preview.minDistance = minDist;
    preview.wireSurcharge = static_cast<int>(std::floor(minDist * wireCostPerPixel_));
    preview.totalCost = baseTowerCost + preview.wireSurcharge;
    return preview;
}

unsigned int PowerGrid::addTowerNode(int padId, Vector2 padPos) {
    const unsigned int newId = powerGraph_.getVertexCount();
    PowerNode node{};
    node.nodeId = newId;
    node.padId = padId;
    node.position = padPos;
    node.isGenerator = false;

    powerGraph_.addVertex(node);
    for (unsigned int i = 0; i < newId; ++i) {
        const float dist = euclideanDistance(padPos, powerGraph_.getVertex(i).position);
        powerGraph_.addEdge(newId, i, dist);
    }

    rebuildMST();
    return newId;
}

void PowerGrid::removeLastTowerNode() {
    const unsigned int count = powerGraph_.getVertexCount();
    if (count <= 1) {
        return; // Never remove Vertex 0 (the Power Generator)
    }

    dsa::DynamicSafeArray<PowerNode> keptNodes;
    for (unsigned int i = 0; i < count - 1; ++i) {
        keptNodes.push_back(powerGraph_.getVertex(i));
    }

    powerGraph_.clear();
    for (unsigned int i = 0; i < keptNodes.getSize(); ++i) {
        PowerNode n = keptNodes[i];
        n.nodeId = i;
        powerGraph_.addVertex(n);
        for (unsigned int j = 0; j < i; ++j) {
            const float dist = euclideanDistance(n.position, powerGraph_.getVertex(j).position);
            powerGraph_.addEdge(i, j, dist);
        }
    }

    rebuildMST();
}

void PowerGrid::rebuildMST() {
    activeWires_.clear();
    totalWireLength_ = 0.0f;

    if (powerGraph_.getVertexCount() <= 1) {
        return;
    }

    const auto mstEdges = dsa::algorithms::primMSTEdges(powerGraph_, 0);
    for (unsigned int i = 0; i < mstEdges.getSize(); ++i) {
        const auto& e = mstEdges[i];
        PowerWire wire{};
        wire.fromNode = e.from;
        wire.toNode = e.to;
        wire.startPos = powerGraph_.getVertex(e.from).position;
        wire.endPos = powerGraph_.getVertex(e.to).position;
        wire.length = e.weight;
        activeWires_.push_back(wire);
        totalWireLength_ += e.weight;
    }
}

void PowerGrid::renderWires() const {
    for (unsigned int i = 0; i < activeWires_.getSize(); ++i) {
        const PowerWire& w = activeWires_[i];
        DrawLineEx(w.startPos, w.endPos, 7.0f, {26, 26, 26, 235});
        DrawLineEx(w.startPos, w.endPos, 3.2f, {255, 209, 59, 255});
        DrawCircleV(w.endPos, 6.0f, {45, 170, 226, 255});
    }
}

void PowerGrid::renderPreviewWire(Vector2 candidatePos, bool affordable) const {
    const WireCostPreview preview = previewPlacement(candidatePos, 0);
    if (!preview.valid) {
        return;
    }
    const Color core = affordable ? Color{45, 170, 226, 220} : Color{230, 65, 55, 220};
    DrawLineEx(preview.nearestNodePos, candidatePos, 7.0f, {26, 26, 26, 200});
    DrawLineEx(preview.nearestNodePos, candidatePos, 3.0f, core);
}

} // namespace game::systems
