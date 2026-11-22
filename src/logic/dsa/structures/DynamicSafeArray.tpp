#pragma once

#include <stdexcept>
#include "DynamicSafeArray.h"

template <typename T>
DynamicSafeArray<T>::DynamicSafeArray(unsigned int initCap) {
    data = new T[initCap];
    size = 0;
    capacity = initCap;
}

template <typename T>
DynamicSafeArray<T>::~DynamicSafeArray() {
    delete[] data;
}

template <typename T>
T& DynamicSafeArray<T>::at(unsigned int idx) {
    if (idx >= size) {
        throw std::out_of_range("Index out of range");
    }
    return data[idx];
}

template <typename T>
void DynamicSafeArray<T>::push_back(const T& val) {
    if (size >= capacity) {
        resize(capacity * 2);
    }
    data[size++] = val;
}

template <typename T>
unsigned int DynamicSafeArray<T>::getSize() const {
    return size;
}

template <typename T>
void DynamicSafeArray<T>::resize(unsigned int newCap) {
    T* newData = new T[newCap];
    for (unsigned int i = 0; i < size; ++i) {
        newData[i] = data[i];
    }
    delete[] data;
    data = newData;
    capacity = newCap;
}
