#pragma once

#include <stdexcept>
#include "DynamicSafeArray.h"

namespace dsa {

template <typename T>
class Graph {
    DynamicSafeArray<DynamicSafeArray<unsigned int>> adj;
    DynamicSafeArray<T> vertices;
    bool directed;

public:
    Graph(bool directed = false) : directed(directed) {}

    unsigned int addVertex(const T& value) {
        unsigned int id = vertices.getSize();
        vertices.push_back(value);
        adj.push_back(DynamicSafeArray<unsigned int>());
        return id;
    }

    void addEdge(unsigned int u, unsigned int v) {
        if (u >= adj.getSize() || v >= adj.getSize())
            throw std::out_of_range("Invalid vertex");
        adj.at(u).push_back(v);
        if (!directed)
            adj.at(v).push_back(u);
    }

    const T& getVertex(unsigned int i) const {
        if (i >= vertices.getSize())
            throw std::out_of_range("Invalid vertex");
        return vertices.at(i);
    }

    const DynamicSafeArray<unsigned int>& getNeighbors(unsigned int u) const {
        if (u >= adj.getSize())
            throw std::out_of_range("Invalid vertex");
        return adj.at(u);
    }

    bool hasEdge(unsigned int u, unsigned int v) const {
        const auto& neighbors = getNeighbors(u);
        for (unsigned int i = 0; i < neighbors.getSize(); ++i)
            if (neighbors.at(i) == v) return true;
        return false;
    }

    unsigned int getDegree(unsigned int u) const {
        return getNeighbors(u).getSize();
    }

    unsigned int getVertexCount() const { return vertices.getSize(); }
    unsigned int getEdgeCount() const {
        unsigned int count = 0;
        for (unsigned int i = 0; i < adj.getSize(); ++i)
            count += adj.at(i).getSize();
        return directed ? count : count / 2;
    }

    bool empty() const { return vertices.empty(); }
};

} // namespace dsa
