#pragma once

#include <stdexcept>
#include <utility>
#include "DynamicSafeArray.h"

namespace dsa {

template <typename T>
class BinaryHeap {
    DynamicSafeArray<T> data;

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
    void push(const T& value) {
        data.push_back(value);
        sift_up(data.getSize() - 1);
    }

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

    const T& top() const {
        if (data.empty()) throw std::out_of_range("top on empty heap");
        return data.at(0);
    }

    unsigned int getSize() const {
        return data.getSize();
    }

    bool empty() const {
        return data.empty();
    }
};

} // namespace dsa
