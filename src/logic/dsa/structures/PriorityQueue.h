#pragma once

#include <stdexcept>
#include "BinaryHeap.h"

namespace dsa {

/**
 * @brief Priority queue adapter backed by BinaryHeap (max-heap by default, or min-heap if @p MinHeap is true).
 * @tparam T Comparable element type supporting operator<.
 * @tparam MinHeap False for a max-priority queue (default), true for a min-priority queue.
 */
template <typename T, bool MinHeap = false>
class PriorityQueue {
    BinaryHeap<T, MinHeap> heap;
public:
    /**
     * @brief Inserts an element into the priority queue.
     * @param value Element to insert.
     * @complexity O(log N) amortized time.
     */
    void push(const T& value) {
        heap.push(value);
    }

    /**
     * @brief Extracts and returns the highest-priority element.
     * @return Extracted top element.
     * @throws std::out_of_range if the priority queue is empty.
     * @complexity O(log N) time.
     */
    T pop() {
        return heap.pop();
    }

    /**
     * @brief Returns a read-only reference to the highest-priority element.
     * @return Const reference to the top element.
     * @throws std::out_of_range if the priority queue is empty.
     * @complexity O(1) time and space.
     */
    const T& top() const {
        return heap.top();
    }

    /**
     * @brief Returns the number of elements currently in the priority queue.
     * @return Current element count.
     * @complexity O(1) time and space.
     */
    unsigned int getSize() const {
        return heap.getSize();
    }

    /**
     * @brief Checks whether the priority queue is empty.
     * @return true if empty, false otherwise.
     * @complexity O(1) time and space.
     */
    bool empty() const {
        return heap.empty();
    }
};

} // namespace dsa
