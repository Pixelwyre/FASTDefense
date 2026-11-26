#pragma once

#include <iostream>
#include <limits>
#include <stdexcept>
#include <utility>

#include "../structures/DynamicSafeArray.h"
#include "../structures/DoublyLinkedList.h"
#include "../structures/Queue.h"
#include "../structures/Stack.h"
#include "../structures/PriorityQueue.h"
#include "../structures/Graph.h"

namespace dsa::algorithms {

/**
 * @brief Traverses the graph in Breadth-First Search order starting from @p start.
 * @tparam T Vertex payload type stored in @p adj.
 * @param start Zero-based starting vertex ID.
 * @param adj Graph to traverse.
 * @throws std::out_of_range if @p start >= adj.getVertexCount().
 * @complexity O(V + E) time, O(V) auxiliary space.
 */
template <typename T>
void bfs(unsigned int start, const Graph<T>& adj) {
    unsigned int n = adj.getVertexCount();
    DynamicSafeArray visited(n, false);
    Queue<unsigned int> q;

    visited[start] = true;
    q.enqueue(start);

    while (!q.empty()) {
        unsigned int node = q.front();
        q.dequeue();
        std::cout << node << " ";

        for (unsigned int neighbor : adj.getNeighbors(node)) {
            if (!visited[neighbor]) {
                visited[neighbor] = true;
                q.enqueue(neighbor);
            }
        }
    }
}

// TODO(gameplay): Add bfsShortestPath(graph, start, goal) returning DynamicSafeArray<unsigned int>
// via parent tracking and bfsHasPath(graph, start, goal) returning bool for barricade checks.

// ============================================================================
// 2. Dijkstra's Shortest Path
// ============================================================================


// ============================================================================
// 3. Prim's Minimum Spanning Tree (MST)
// ============================================================================


// ============================================================================
// 4. Recursive Backtracking (Path / Barricade Validation)
// ============================================================================


// ============================================================================
// 5. Merge Sort (Stable Y-Depth Sorting)
// ============================================================================


} // namespace dsa::algorithms
