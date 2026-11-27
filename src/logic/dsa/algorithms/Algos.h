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
 * @brief Computes an unweighted shortest path from @p start to @p goal avoiding @p blocked vertices.
 * @tparam T Vertex payload type stored in @p adj.
 * @param adj Navigation graph.
 * @param blocked Boolean mask of impassable vertex IDs.
 * @param start Source vertex ID.
 * @param goal Target vertex ID.
 * @return Ordered vertex IDs from @p start to @p goal, or an empty array if unreachable.
 * @complexity O(V + E) time, O(V) auxiliary space.
 */
template <typename T>
DynamicSafeArray<unsigned int> bfsShortestPath(const Graph<T>& adj,
                                               const DynamicSafeArray<bool>& blocked,
                                               unsigned int start,
                                               unsigned int goal) {
    DynamicSafeArray<unsigned int> path;
    unsigned int n = adj.getVertexCount();
    if (start >= n || goal >= n || blocked.getSize() < n) return path;
    if (blocked[start] || blocked[goal]) return path;

    DynamicSafeArray<bool> visited(n, false);
    DynamicSafeArray<int> parent(n, -1);
    Queue<unsigned int> q;

    visited[start] = true;
    q.enqueue(start);

    bool found = false;
    while (!q.empty()) {
        unsigned int u = q.front();
        q.dequeue();
        if (u == goal) {
            found = true;
            break;
        }
        for (const auto& edge : adj.getNeighbors(u)) {
            if (!blocked[edge.to] && !visited[edge.to]) {
                visited[edge.to] = true;
                parent[edge.to] = static_cast<int>(u);
                q.enqueue(edge.to);
            }
        }
    }

    if (!found) return path;

    Stack<unsigned int> rev;
    int curr = static_cast<int>(goal);
    while (curr != -1) {
        rev.push(static_cast<unsigned int>(curr));
        curr = parent[static_cast<unsigned int>(curr)];
    }
    while (!rev.empty()) {
        path.push_back(rev.top());
        rev.pop();
    }
    return path;
}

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
 * @brief Computes the minimum-cost weighted path from @p start to @p goal avoiding @p blocked vertices.
 * @tparam T Vertex payload type stored in @p adj.
 * @param adj Weighted navigation graph.
 * @param blocked Boolean mask of impassable vertex IDs.
 * @param start Source vertex ID.
 * @param goal Target vertex ID.
 * @return Ordered vertex IDs from @p start to @p goal, or an empty array if unreachable.
 * @complexity O((V + E) log V) time, O(V + E) auxiliary space.
 */
template <typename T>
DynamicSafeArray<unsigned int> dijkstraShortestPath(const Graph<T>& adj,
                                                    const DynamicSafeArray<bool>& blocked,
                                                    unsigned int start,
                                                    unsigned int goal) {
    DynamicSafeArray<unsigned int> path;
    unsigned int n = adj.getVertexCount();
    if (start >= n || goal >= n || blocked.getSize() < n) return path;
    if (blocked[start] || blocked[goal]) return path;

    const float inf = std::numeric_limits<float>::infinity();
    DynamicSafeArray<float> dist(n, inf);
    DynamicSafeArray<int> parent(n, -1);
    PriorityQueue<HeapNode, true> pq;

    dist[start] = 0.0f;
    pq.push(HeapNode{0.0f, start});

    while (!pq.empty()) {
        HeapNode curr = pq.pop();
        if (curr.dist > dist[curr.vertex]) continue;
        if (curr.vertex == goal) break;

        for (const auto& edge : adj.getNeighbors(curr.vertex)) {
            if (blocked[edge.to]) continue;
            float nextDist = dist[curr.vertex] + edge.weight;
            if (nextDist < dist[edge.to]) {
                dist[edge.to] = nextDist;
                parent[edge.to] = static_cast<int>(curr.vertex);
                pq.push(HeapNode{nextDist, edge.to});
            }
        }
    }

    if (dist[goal] == inf) return path;

    Stack<unsigned int> rev;
    int curr = static_cast<int>(goal);
    while (curr != -1) {
        rev.push(static_cast<unsigned int>(curr));
        curr = parent[static_cast<unsigned int>(curr)];
    }
    while (!rev.empty()) {
        path.push_back(rev.top());
        rev.pop();
    }
    return path;
}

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

/**
 * @brief Directed tree edge selected by Prim's Minimum Spanning Tree algorithm.
 */
struct MSTEdge {
    unsigned int from{0};
    unsigned int to{0};
    float weight{0.0f};
};

namespace detail {

struct PrimEdgeCandidate {
    float weight;
    unsigned int vertex;
    unsigned int parent;
    bool hasParent;

    bool operator<(const PrimEdgeCandidate& other) const {
        return weight < other.weight;
    }
};

} // namespace detail

/**
 * @brief Builds the Minimum Spanning Tree edge list rooted at @p root using Prim's algorithm.
 * @tparam T Vertex payload type stored in @p adj.
 * @param adj Connected undirected weighted graph.
 * @param root Root vertex ID (0 for the stage's Power Generator).
 * @return Selected MST edges linking powered towers without cycles.
 * @complexity O((V + E) log V) time, O(V + E) auxiliary space.
 */
template <typename T>
DynamicSafeArray<MSTEdge> primMSTEdges(const Graph<T>& adj, unsigned int root = 0) {
    DynamicSafeArray<MSTEdge> edges;
    unsigned int n = adj.getVertexCount();
    if (n == 0 || root >= n) return edges;

    DynamicSafeArray<bool> inTree(n, false);
    PriorityQueue<detail::PrimEdgeCandidate, true> pq;
    pq.push(detail::PrimEdgeCandidate{0.0f, root, 0, false});

    while (!pq.empty()) {
        detail::PrimEdgeCandidate curr = pq.pop();
        if (inTree[curr.vertex]) continue;
        inTree[curr.vertex] = true;

        if (curr.hasParent) {
            edges.push_back(MSTEdge{curr.parent, curr.vertex, curr.weight});
        }

        for (const auto& edge : adj.getNeighbors(curr.vertex)) {
            if (!inTree[edge.to]) {
                pq.push(detail::PrimEdgeCandidate{edge.weight, edge.to, curr.vertex, true});
            }
        }
    }

    return edges;
}

/**
 * @brief Checks whether an unblocked path exists from @p start to @p goal using BFS.
 * @tparam T Vertex payload type stored in @p adj.
 * @param adj Navigation graph.
 * @param blocked Boolean mask of blocked vertex IDs (size >= adj.getVertexCount()).
 * @param start Source vertex ID.
 * @param goal Target vertex ID.
 * @return true if @p goal is reachable from @p start without stepping on blocked vertices.
 * @complexity O(V + E) time, O(V) auxiliary space.
 */
template <typename T>
bool hasUnblockedPath(const Graph<T>& adj,
                      const DynamicSafeArray<bool>& blocked,
                      unsigned int start,
                      unsigned int goal) {
    unsigned int n = adj.getVertexCount();
    if (start >= n || goal >= n || blocked.getSize() < n) return false;
    if (blocked[start] || blocked[goal]) return false;
    if (start == goal) return true;

    DynamicSafeArray<bool> visited(n, false);
    Queue<unsigned int> q;
    visited[start] = true;
    q.enqueue(start);

    while (!q.empty()) {
        unsigned int u = q.front();
        q.dequeue();
        if (u == goal) return true;

        for (const auto& edge : adj.getNeighbors(u)) {
            if (!blocked[edge.to] && !visited[edge.to]) {
                visited[edge.to] = true;
                q.enqueue(edge.to);
            }
        }
    }
    return false;
}

/**
 * @brief Recursively places @p remainingCount barricades from @p candidates while ensuring all spawns reach @p goal.
 * @tparam T Vertex payload type stored in @p adj.
 * @param adj Campus navigation graph.
 * @param candidates Ordered candidate vertex IDs eligible for barricade placement.
 * @param blocked In/out boolean mask updated with placed barricades (restored on backtrack).
 * @param spawns Spawn vertex IDs that must all retain a valid path to @p goal.
 * @param goal Objective vertex ID.
 * @param remainingCount Number of barricades left to place.
 * @param candidateIdx Current index into @p candidates.
 * @return true if @p remainingCount valid barricades were placed without sealing any spawn.
 * @complexity O(b^k * (V + E)) worst-case time where k = remainingCount, O(k + V) auxiliary space.
 */
template <typename T>
bool placeBarricadesBacktrack(const Graph<T>& adj,
                              const DynamicSafeArray<unsigned int>& candidates,
                              DynamicSafeArray<bool>& blocked,
                              const DynamicSafeArray<unsigned int>& spawns,
                              unsigned int goal,
                              unsigned int remainingCount,
                              unsigned int candidateIdx = 0) {
    if (remainingCount == 0) return true;
    if (candidateIdx >= candidates.getSize()) return false;

    unsigned int cell = candidates[candidateIdx];
    bool isEndpoint = (cell == goal);
    if (!isEndpoint) {
        for (unsigned int s : spawns) {
            if (cell == s) {
                isEndpoint = true;
                break;
            }
        }
    }

    if (!isEndpoint && cell < blocked.getSize() && !blocked[cell]) {
        blocked[cell] = true;

        bool allSpawnsReachGoal = true;
        for (unsigned int s : spawns) {
            if (!hasUnblockedPath(adj, blocked, s, goal)) {
                allSpawnsReachGoal = false;
                break;
            }
        }

        if (allSpawnsReachGoal &&
            placeBarricadesBacktrack(adj, candidates, blocked, spawns, goal, remainingCount - 1, candidateIdx + 1)) {
            return true;
        }

        blocked[cell] = false; // backtrack
    }

    return placeBarricadesBacktrack(adj, candidates, blocked, spawns, goal, remainingCount, candidateIdx + 1);
}

namespace detail {

template <typename T, typename Compare>
void mergeRange(DynamicSafeArray<T>& arr,
                DynamicSafeArray<T>& scratch,
                unsigned int left,
                unsigned int mid,
                unsigned int right,
                Compare comp) {
    for (unsigned int k = left; k <= right; ++k) {
        scratch[k] = std::move(arr[k]);
    }

    unsigned int i = left;
    unsigned int j = mid + 1;
    unsigned int out = left;

    while (i <= mid && j <= right) {
        if (!comp(scratch[j], scratch[i])) {
            arr[out++] = std::move(scratch[i++]);
        } else {
            arr[out++] = std::move(scratch[j++]);
        }
    }

    while (i <= mid) {
        arr[out++] = std::move(scratch[i++]);
    }
    while (j <= right) {
        arr[out++] = std::move(scratch[j++]);
    }
}

template <typename T, typename Compare>
void mergeSortRange(DynamicSafeArray<T>& arr,
                    DynamicSafeArray<T>& scratch,
                    unsigned int left,
                    unsigned int right,
                    Compare comp) {
    if (left >= right) return;
    unsigned int mid = left + (right - left) / 2;
    mergeSortRange(arr, scratch, left, mid, comp);
    mergeSortRange(arr, scratch, mid + 1, right, comp);
    mergeRange(arr, scratch, left, mid, right, comp);
}

} // namespace detail

/**
 * @brief Sorts @p arr stably in-place according to strict-weak-order comparator @p comp.
 * @tparam T Element type stored in @p arr (default-constructible and movable).
 * @tparam Compare Callable returning true when the first argument should precede the second.
 * @param arr Array to sort (e.g. active entities sorted by bottom-Y for Painter's Algorithm).
 * @param comp Strict weak ordering predicate.
 * @complexity O(N log N) worst-case time, O(N) auxiliary space (stable).
 */
template <typename T, typename Compare>
void mergeSort(DynamicSafeArray<T>& arr, Compare comp) {
    unsigned int n = arr.getSize();
    if (n <= 1) return;
    DynamicSafeArray<T> scratch(n, T{});
    detail::mergeSortRange(arr, scratch, 0, n - 1, comp);
}

/**
 * @brief Sorts @p arr stably in ascending order using operator<.
 * @tparam T Comparable element type stored in @p arr.
 * @param arr Array to sort.
 * @complexity O(N log N) worst-case time, O(N) auxiliary space (stable).
 */
template <typename T>
void mergeSort(DynamicSafeArray<T>& arr) {
    mergeSort(arr, [](const T& a, const T& b) { return a < b; });
}

} // namespace dsa::algorithms
