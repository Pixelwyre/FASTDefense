#pragma once

#include <stdexcept>
#include <utility>
#include "DynamicSafeArray.h"

namespace dsa {

template <typename T>
DynamicSafeArray<T>::DynamicSafeArray(unsigned int initCap) {
    data = initCap > 0 ? new T[initCap] : nullptr;
    size = 0;
    capacity = initCap;
}

template <typename T>
DynamicSafeArray<T>::DynamicSafeArray(unsigned int count, const T& fillVal) {
    data = count > 0 ? new T[count] : nullptr;
    size = count;
    capacity = count;
    for (unsigned int i = 0; i < count; ++i) {
        data[i] = fillVal;
    }
}

template <typename T>
DynamicSafeArray<T>::~DynamicSafeArray() {
    delete[] data;
}

template <typename T>
DynamicSafeArray<T>::DynamicSafeArray(DynamicSafeArray&& other) noexcept
    : data(other.data), size(other.size), capacity(other.capacity) {
    other.data = nullptr;
    other.size = 0;
    other.capacity = 0;
}

template <typename T>
DynamicSafeArray<T>& DynamicSafeArray<T>::operator=(DynamicSafeArray&& other) noexcept {
    if (this != &other) {
        delete[] data;
        data = other.data;
        size = other.size;
        capacity = other.capacity;
        other.data = nullptr;
        other.size = 0;
        other.capacity = 0;
    }
    return *this;
}

template <typename T>
T& DynamicSafeArray<T>::at(unsigned int idx) {
    if (idx >= size) {
        throw std::out_of_range("Index out of range");
    }
    return data[idx];
}

template <typename T>
const T& DynamicSafeArray<T>::at(unsigned int idx) const {
    if (idx >= size) {
        throw std::out_of_range("Index out of range");
    }
    return data[idx];
}

template <typename T>
T& DynamicSafeArray<T>::operator[](unsigned int idx) {
    return at(idx);
}

template <typename T>
const T& DynamicSafeArray<T>::operator[](unsigned int idx) const {
    return at(idx);
}

template <typename T>
T* DynamicSafeArray<T>::begin() {
    return data;
}

template <typename T>
T* DynamicSafeArray<T>::end() {
    return data + size;
}

template <typename T>
const T* DynamicSafeArray<T>::begin() const {
    return data;
}

template <typename T>
const T* DynamicSafeArray<T>::end() const {
    return data + size;
}

template <typename T>
void DynamicSafeArray<T>::push_back(const T& val) {
    if (size >= capacity) {
        resize(capacity == 0 ? 1 : capacity * 2);
    }
    data[size++] = val;
}

template <typename T>
void DynamicSafeArray<T>::push_back(T&& val) {
    if (size >= capacity) {
        resize(capacity == 0 ? 1 : capacity * 2);
    }
    data[size++] = std::move(val);
}

template <typename T>
void DynamicSafeArray<T>::pop_back() {
    if (size == 0) {
        throw std::out_of_range("pop_back on empty array");
    }
    --size;
}

template <typename T>
void DynamicSafeArray<T>::clear() {
    size = 0;
}

template <typename T>
unsigned int DynamicSafeArray<T>::getSize() const {
    return size;
}

template <typename T>
bool DynamicSafeArray<T>::empty() const {
    return size == 0;
}

template <typename T>
void DynamicSafeArray<T>::resize(unsigned int newCap) {
    T* newData = new T[newCap];
    for (unsigned int i = 0; i < size; ++i) {
        newData[i] = std::move(data[i]);
    }
    delete[] data;
    data = newData;
    capacity = newCap;
}

} // namespace dsa
