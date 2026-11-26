#pragma once

#include <stdexcept>
#include <utility>
#include "DynamicSafeArray.h"

namespace dsa {

/**
 * @brief Array-backed complete binary heap (max-heap by default, or min-heap when @p MinHeap is true).
 * @tparam T Comparable element type supporting operator<.
 * @tparam MinHeap False for a max-heap (default), true for a min-heap.
 */
template <typename T, bool MinHeap = false>
class BinaryHeap {
    DynamicSafeArray<T> data;

    /**
     * @brief Returns true if @p a should sit higher in the heap than @p b.
     * @complexity O(1) time and space.
     */
    bool hasHigherPriority(const T& a, const T& b) const {
        if constexpr (MinHeap) {
            return a < b;
        } else {
            return b < a;
        }
    }

    /**
     * @brief Restores heap order by moving node @p i upward toward the root.
     * @param i Index of the newly inserted element.
     * @complexity O(log N) time, O(1) auxiliary space.
     */
    void sift_up(unsigned int i) {
        while (i > 0) {
            unsigned int parent = (i - 1) / 2;
            if (hasHigherPriority(data.at(i), data.at(parent))) {
                std::swap(data.at(parent), data.at(i));
                i = parent;
            } else {
                break;
            }
        }
    }

    /**
     * @brief Restores heap order by sinking node @p i downward toward the leaves.
     * @param i Index of the element to sift down.
     * @complexity O(log N) time, O(1) auxiliary space.
     */
    void sift_down(unsigned int i) {
        unsigned int size = data.getSize();
        while (true) {
            unsigned int left = 2 * i + 1;
            unsigned int right = 2 * i + 2;
            unsigned int best = i;

            if (left < size && hasHigherPriority(data.at(left), data.at(best))) {
                best = left;
            }
            if (right < size && hasHigherPriority(data.at(right), data.at(best))) {
                best = right;
            }
            if (best != i) {
                std::swap(data.at(i), data.at(best));
                i = best;
            } else {
                break;
            }
        }
    }

public:
    /**
     * @brief Inserts @p value into the heap and preserves the heap invariant.
     * @param value Element to insert.
     * @complexity O(log N) amortized time.
     */
    void push(const T& value) {
        data.push_back(value);
        sift_up(data.getSize() - 1);
    }

    /**
     * @brief Removes and returns the highest-priority element at the root.
     * @return Value of the extracted root element.
     * @throws std::out_of_range if the heap is empty.
     * @complexity O(log N) time, O(1) auxiliary space.
     */
    T pop() {
        if (data.empty()) throw std::out_of_range("pop on empty heap");
        T top = data.at(0);
        data.at(0) = data.at(data.getSize() - 1);
        data.pop_back();
        if (!data.empty()) {
            sift_down(0);
        }
        return top;
    }

    /**
     * @brief Peeks at the root element without removing it.
     * @return Const reference to the root element.
     * @throws std::out_of_range if the heap is empty.
     * @complexity O(1) time and space.
     */
    const T& top() const {
        if (data.empty()) throw std::out_of_range("top on empty heap");
        return data.at(0);
    }

    /**
     * @brief Returns the number of elements in the heap.
     * @return Current element count.
     * @complexity O(1) time and space.
     */
    unsigned int getSize() const {
        return data.getSize();
    }

    /**
     * @brief Checks whether the heap contains zero elements.
     * @return true if empty, false otherwise.
     * @complexity O(1) time and space.
     */
    bool empty() const {
        return data.empty();
    }
};

} // namespace dsa
