#pragma once

#include <stdexcept>
#include "DynamicSafeArray.h"

namespace dsa {

/**
 * @brief Adjacency-list graph storing vertex payloads and neighbor lists in DynamicSafeArray.
 * @tparam T Payload type associated with each vertex.
 */
template <typename T>
class Graph {
    DynamicSafeArray<DynamicSafeArray<unsigned int>> adj;
    DynamicSafeArray<T> vertices;
    bool directed;

public:
    /**
     * @brief Constructs an empty directed or undirected graph.
     * @param directed True for directed edges, false for undirected edges.
     * @complexity O(1) time and space.
     */
    Graph(bool directed = false) : directed(directed) {}

    /**
     * @brief Adds a vertex with payload @p value and returns its zero-based ID.
     * @param value Vertex payload data.
     * @return Newly assigned vertex index.
     * @complexity O(1) amortized time.
     */
    unsigned int addVertex(const T& value) {
        unsigned int id = vertices.getSize();
        vertices.push_back(value);
        adj.push_back(DynamicSafeArray<unsigned int>());
        return id;
    }

    /**
     * @brief Connects vertex @p u to vertex @p v (and @p v to @p u if undirected).
     * @param u Source vertex ID.
     * @param v Destination vertex ID.
     * @throws std::out_of_range if either vertex ID is invalid.
     * @complexity O(1) amortized time.
     */
    void addEdge(unsigned int u, unsigned int v) {
        if (u >= adj.getSize() || v >= adj.getSize())
            throw std::out_of_range("Invalid vertex");
        adj.at(u).push_back(v);
        if (!directed)
            adj.at(v).push_back(u);
    }

    /**
     * @brief Retrieves the payload stored at vertex @p i.
     * @param i Zero-based vertex ID.
     * @return Const reference to the vertex payload.
     * @throws std::out_of_range if @p i >= vertex count.
     * @complexity O(1) time and space.
     */
    const T& getVertex(unsigned int i) const {
        if (i >= vertices.getSize())
            throw std::out_of_range("Invalid vertex");
        return vertices.at(i);
    }

    /**
     * @brief Returns the adjacency list of neighbor IDs for vertex @p u.
     * @param u Zero-based vertex ID.
     * @return Const reference to the neighbor list of @p u.
     * @throws std::out_of_range if @p u >= vertex count.
     * @complexity O(1) time and space.
     */
    const DynamicSafeArray<unsigned int>& getNeighbors(unsigned int u) const {
        if (u >= adj.getSize())
            throw std::out_of_range("Invalid vertex");
        return adj.at(u);
    }

    /**
     * @brief Checks whether a direct edge exists from @p u to @p v.
     * @param u Source vertex ID.
     * @param v Target vertex ID.
     * @return true if @p v is in the adjacency list of @p u.
     * @throws std::out_of_range if @p u >= vertex count.
     * @complexity O(deg(u)) time, O(1) space.
     */
    bool hasEdge(unsigned int u, unsigned int v) const {
        const auto& neighbors = getNeighbors(u);
        for (unsigned int i = 0; i < neighbors.getSize(); ++i)
            if (neighbors.at(i) == v) return true;
        return false;
    }

    /**
     * @brief Returns the out-degree (or degree for undirected graphs) of vertex @p u.
     * @param u Zero-based vertex ID.
     * @return Number of adjacent edges from @p u.
     * @throws std::out_of_range if @p u >= vertex count.
     * @complexity O(1) time and space.
     */
    unsigned int getDegree(unsigned int u) const {
        return getNeighbors(u).getSize();
    }

    /**
     * @brief Returns the total number of vertices in the graph.
     * @return Vertex count.
     * @complexity O(1) time and space.
     */
    unsigned int getVertexCount() const { return vertices.getSize(); }

    /**
     * @brief Returns the total number of edges in the graph.
     * @return Edge count (halved for undirected graphs).
     * @complexity O(V) time, O(1) space.
     */
    unsigned int getEdgeCount() const {
        unsigned int count = 0;
        for (unsigned int i = 0; i < adj.getSize(); ++i)
            count += adj.at(i).getSize();
        return directed ? count : count / 2;
    }

    /**
     * @brief Checks whether the graph has zero vertices.
     * @return true if empty, false otherwise.
     * @complexity O(1) time and space.
     */
    bool empty() const { return vertices.empty(); }
};

} // namespace dsa
