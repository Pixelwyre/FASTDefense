#pragma once

#include <stdexcept>
#include <utility>
#include "DynamicSafeArray.h"

namespace dsa {

/**
 * @brief Array-backed complete binary max-heap implemented over DynamicSafeArray.
 * @tparam T Comparable element type supporting operator< and operator>.
 */
template <typename T>
class BinaryHeap {
    DynamicSafeArray<T> data;

    /**
     * @brief Restores heap order by moving node @p i upward toward the root.
     * @param i Index of the newly inserted element.
     * @complexity O(log N) time, O(1) auxiliary space.
     */
    void sift_up(unsigned int i) {
        while (i > 0) {
            unsigned int parent = (i - 1) / 2;
            if (data.at(parent) < data.at(i)) {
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
            unsigned int largest = i;

            if (left < size && data.at(left) > data.at(largest)) {
                largest = left;
            }
            if (right < size && data.at(right) > data.at(largest)) {
                largest = right;
            }
            if (largest != i) {
                std::swap(data.at(i), data.at(largest));
                i = largest;
            } else {
                break;
            }
        }
    }

public:
    /**
     * @brief Inserts @p value into the heap and preserves the max-heap invariant.
     * @param value Element to insert.
     * @complexity O(log N) amortized time.
     */
    void push(const T& value) {
        data.push_back(value);
        sift_up(data.getSize() - 1);
    }

    /**
     * @brief Removes and returns the maximum element at the root.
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
     * @brief Peeks at the maximum element without removing it.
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
