#pragma once

#include <stdexcept>
#include "DoublyLinkedList.h"

namespace dsa {

template <typename T>
class Stack {
    DoublyLinkedList<T> list;
public:
    void push(const T& value) {
        list.push_back(value);
    }

    void pop() {
        if (list.empty()) throw std::out_of_range("pop on empty stack");
        list.pop_back();
    }

    T& top() {
        if (list.empty()) throw std::out_of_range("top on empty stack");
        return list.at(list.getSize() - 1);
    }

    const T& top() const {
        if (list.empty()) throw std::out_of_range("top on empty stack");
        return list.at(list.getSize() - 1);
    }

    unsigned int getSize() const {
        return list.getSize();
    }

    bool empty() const {
        return list.empty();
    }
};

} // namespace dsa
