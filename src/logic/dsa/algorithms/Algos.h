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
 * @brief Priority-queue frontier entry pairing cumulative path/edge cost with a vertex ID.
 */
struct HeapNode {
    float dist;
    unsigned int vertex;

    bool operator<(const HeapNode& other) const {
        return dist < other.dist;
    }
};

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

        for (const auto& edge : adj.getNeighbors(node)) {
            if (!visited[edge.to]) {
                visited[edge.to] = true;
                q.enqueue(edge.to);
            }
        }
    }
}

// TODO(gameplay): Add bfsShortestPath(graph, start, goal) returning DynamicSafeArray<unsigned int>
// via parent tracking and bfsHasPath(graph, start, goal) returning bool for barricade checks.

/**
 * @brief Computes shortest-path distances from @p start to all vertices using Dijkstra's algorithm.
 * @tparam T Vertex payload type stored in @p adj.
 * @param start Zero-based source vertex ID.
 * @param adj Weighted graph (non-negative edge weights).
 * @throws std::out_of_range if @p start >= adj.getVertexCount().
 * @complexity O((V + E) log V) time, O(V + E) auxiliary space.
 */
template <typename T>
void dijkstra(unsigned int start, const Graph<T>& adj) {
    PriorityQueue<HeapNode, true> pq;
    DynamicSafeArray dist(adj.getVertexCount(), std::numeric_limits<float>::infinity());

    pq.push(HeapNode{0, start});
    dist[start] = 0;

    while (!pq.empty()) {
        HeapNode curr = pq.pop();
        if (curr.dist > dist[curr.vertex]) continue;

        for (const auto& x : adj.getNeighbors(curr.vertex)) {
            if (dist[curr.vertex] + x.weight < dist[x.to]) {
                dist[x.to] = dist[curr.vertex] + x.weight;
                pq.push(HeapNode{dist[x.to], x.to});
            }
        }
    }

    std::cout << "Vertex Distance from Source" << std::endl;
    for (unsigned int i = 0; i < adj.getVertexCount(); i++) std::cout << i << "\t\t" << dist[i] << std::endl;
}

// TODO(gameplay): Add dijkstraShortestPath(graph, start, goal) returning DynamicSafeArray<unsigned int>
// via parent tracking for weighted enemy routing across grass and Ice Tower slow zones.

/**
 * @brief Computes the total edge weight of the Minimum Spanning Tree starting at vertex 0 using Prim's algorithm.
 * @tparam T Vertex payload type stored in @p adj.
 * @param adj Connected undirected weighted graph.
 * @return Sum of edge weights in the MST, or 0.0f if @p adj is empty.
 * @complexity O((V + E) log V) time, O(V + E) auxiliary space.
 */
template <typename T>
float primMST(const Graph<T>& adj) {
    unsigned int size = adj.getVertexCount();
    if (size == 0) return 0.0f;

    PriorityQueue<HeapNode, true> pq;
    DynamicSafeArray visited(size, false);

    float res = 0.0f;
    pq.push(HeapNode{0.0f, 0});

    while (!pq.empty()) {
        HeapNode p = pq.pop();

        float wt = p.dist;
        unsigned int u = p.vertex;

        if (visited[u]) continue;

        res += wt;
        visited[u] = true;

        for (const auto& edge : adj.getNeighbors(u)) {
            unsigned int v = edge.to;
            float weight = edge.weight;

            if (!visited[v]) pq.push(HeapNode{weight, v});
        }
    }

    return res;
}

// TODO(gameplay): Add primMSTEdges(adj, root) returning DynamicSafeArray<MSTEdge> (from, to, weight)
// so PowerGrid can render live MST cables from the generator (vertex 0) to placed towers.

// ============================================================================
// 4. Recursive Backtracking (Path / Barricade Validation)
// ============================================================================


// ============================================================================
// 5. Merge Sort (Stable Y-Depth Sorting)
// ============================================================================


} // namespace dsa::algorithms
