#pragma once

#include <stdexcept>
#include "DoublyLinkedList.h"

namespace dsa {

template <typename T>
class Queue {
    DoublyLinkedList<T> list;
public:
    void enqueue(const T& value) {
        list.push_back(value);
    }

    void dequeue() {
        list.pop_front();
    }

    T& front() {
        if (list.empty()) throw std::out_of_range("front on empty queue");
        return list.at(0);
    }

    const T& front() const {
        if (list.empty()) throw std::out_of_range("front on empty queue");
        return list.at(0);
    }

    unsigned int getSize() const {
        return list.getSize();
    }

    bool empty() const {
        return list.empty();
    }
};

} // namespace dsa
