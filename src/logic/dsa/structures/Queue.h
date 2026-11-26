#pragma once

#include <stdexcept>
#include "DoublyLinkedList.h"

namespace dsa {

/**
 * @brief FIFO queue backed by DoublyLinkedList.
 * @tparam T Element type stored in the queue.
 */
template <typename T>
class Queue {
    DoublyLinkedList<T> list;
public:
    /**
     * @brief Appends an element to the back of the queue.
     * @param value Element value to enqueue.
     * @complexity O(1) time and space.
     */
    void enqueue(const T& value) {
        list.push_back(value);
    }

    /**
     * @brief Removes the element at the front of the queue.
     * @throws std::out_of_range if the queue is empty.
     * @complexity O(1) time and space.
     */
    void dequeue() {
        list.pop_front();
    }

    /**
     * @brief Returns a mutable reference to the front element.
     * @return Reference to the oldest queued element.
     * @throws std::out_of_range if the queue is empty.
     * @complexity O(1) time and space.
     */
    T& front() {
        if (list.empty()) throw std::out_of_range("front on empty queue");
        return list.at(0);
    }

    /**
     * @brief Returns a read-only reference to the front element.
     * @return Const reference to the oldest queued element.
     * @throws std::out_of_range if the queue is empty.
     * @complexity O(1) time and space.
     */
    const T& front() const {
        if (list.empty()) throw std::out_of_range("front on empty queue");
        return list.at(0);
    }

    /**
     * @brief Returns the number of elements in the queue.
     * @return Current element count.
     * @complexity O(1) time and space.
     */
    unsigned int getSize() const {
        return list.getSize();
    }

    /**
     * @brief Checks whether the queue is empty.
     * @return true if no elements are queued, false otherwise.
     * @complexity O(1) time and space.
     */
    bool empty() const {
        return list.empty();
    }
};

} // namespace dsa
