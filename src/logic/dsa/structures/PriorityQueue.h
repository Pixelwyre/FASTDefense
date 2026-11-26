#pragma once

#include <stdexcept>
#include "BinaryHeap.h"

namespace dsa {

template <typename T>
class PriorityQueue {
    BinaryHeap<T> heap;
public:
    void push(const T& value) {
        heap.push(value);
    }

    T pop() {
        return heap.pop();
    }

    const T& top() const {
        return heap.top();
    }

    unsigned int getSize() const {
        return heap.getSize();
    }

    bool empty() const {
        return heap.empty();
    }
};

} // namespace dsa
