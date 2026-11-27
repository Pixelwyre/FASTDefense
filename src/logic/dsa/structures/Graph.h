#pragma once

#include <stdexcept>
#include "DynamicSafeArray.h"

namespace dsa {

/**
 * @brief Weighted adjacency-list graph storing vertex payloads and neighbor edges in DynamicSafeArray.
 * @tparam T Payload type associated with each vertex.
 */
template <typename T>
class Graph {
public:
    /**
     * @brief Directed weighted adjacency entry pointing to neighbor vertex @c to.
     */
    struct Edge {
        unsigned int to;
        float weight;
    };

private:
    DynamicSafeArray<DynamicSafeArray<Edge>> adj;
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
        adj.push_back(DynamicSafeArray<Edge>());
        return id;
    }

    /**
     * @brief Connects vertex @p u to vertex @p v with @p weight (and @p v to @p u if undirected).
     * @param u Source vertex ID.
     * @param v Destination vertex ID.
     * @param weight Edge traversal cost (defaults to 1.0f for unweighted graphs).
     * @throws std::out_of_range if either vertex ID is invalid.
     * @complexity O(1) amortized time.
     */
    void addEdge(unsigned int u, unsigned int v, float weight = 1.0f) {
        if (u >= adj.getSize() || v >= adj.getSize())
            throw std::out_of_range("Invalid vertex");
        adj.at(u).push_back({v, weight});
        if (!directed)
            adj.at(v).push_back({u, weight});
    }

    /**
     * @brief Updates the traversal weight of an existing edge between @p u and @p v.
     * @param u Source vertex ID.
     * @param v Destination vertex ID.
     * @param weight New edge weight (e.g. elevated cost inside an Ice Tower slow zone).
     * @throws std::out_of_range if either vertex ID is invalid.
     * @complexity O(deg(u) + deg(v)) time, O(1) space.
     */
    void setEdgeWeight(unsigned int u, unsigned int v, float weight) {
        if (u >= adj.getSize() || v >= adj.getSize())
            throw std::out_of_range("Invalid vertex");
        auto& uNeighbors = adj.at(u);
        for (unsigned int i = 0; i < uNeighbors.getSize(); ++i) {
            if (uNeighbors.at(i).to == v) {
                uNeighbors.at(i).weight = weight;
            }
        }
        if (!directed) {
            auto& vNeighbors = adj.at(v);
            for (unsigned int i = 0; i < vNeighbors.getSize(); ++i) {
                if (vNeighbors.at(i).to == u) {
                    vNeighbors.at(i).weight = weight;
                }
            }
        }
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
     * @brief Returns the adjacency list of weighted edges leaving vertex @p u.
     * @param u Zero-based vertex ID.
     * @return Const reference to the outgoing Edge list of @p u.
     * @throws std::out_of_range if @p u >= vertex count.
     * @complexity O(1) time and space.
     */
    const DynamicSafeArray<Edge>& getNeighbors(unsigned int u) const {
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
            if (neighbors.at(i).to == v) return true;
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

    /**
     * @brief Removes all vertices and adjacency lists from the graph.
     * @complexity O(V) time, O(1) auxiliary space.
     */
    void clear() {
        adj.clear();
        vertices.clear();
    }
};

} // namespace dsa
