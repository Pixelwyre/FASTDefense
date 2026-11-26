#pragma once

#include <stdexcept>
#include "DoublyLinkedList.h"

namespace dsa {

/**
 * @brief LIFO stack backed by DoublyLinkedList.
 * @tparam T Element type stored on the stack.
 */
template <typename T>
class Stack {
    DoublyLinkedList<T> list;
public:
    /**
     * @brief Pushes an element onto the top of the stack.
     * @param value Element value to push.
     * @complexity O(1) time and space.
     */
    void push(const T& value) {
        list.push_back(value);
    }

    /**
     * @brief Removes the element on top of the stack.
     * @throws std::out_of_range if the stack is empty.
     * @complexity O(1) time and space.
     */
    void pop() {
        if (list.empty()) throw std::out_of_range("pop on empty stack");
        list.pop_back();
    }

    /**
     * @brief Returns a mutable reference to the top element.
     * @return Reference to the most recently pushed element.
     * @throws std::out_of_range if the stack is empty.
     * @complexity O(1) time and space.
     */
    T& top() {
        if (list.empty()) throw std::out_of_range("top on empty stack");
        return list.at(list.getSize() - 1);
    }

    /**
     * @brief Returns a read-only reference to the top element.
     * @return Const reference to the most recently pushed element.
     * @throws std::out_of_range if the stack is empty.
     * @complexity O(1) time and space.
     */
    const T& top() const {
        if (list.empty()) throw std::out_of_range("top on empty stack");
        return list.at(list.getSize() - 1);
    }

    /**
     * @brief Returns the number of elements on the stack.
     * @return Current element count.
     * @complexity O(1) time and space.
     */
    unsigned int getSize() const {
        return list.getSize();
    }

    /**
     * @brief Checks whether the stack is empty.
     * @return true if the stack has zero elements, false otherwise.
     * @complexity O(1) time and space.
     */
    bool empty() const {
        return list.empty();
    }
};

} // namespace dsa
