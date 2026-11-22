#pragma once

template <typename T>
class DynamicSafeArray {
    T* data;
    unsigned int size;
    unsigned int capacity;
public:
    DynamicSafeArray(unsigned int initCap = 10);
    ~DynamicSafeArray();
    DynamicSafeArray(const DynamicSafeArray&) = delete; //prevents double free
    DynamicSafeArray& operator=(const DynamicSafeArray&) = delete;

    T& at(unsigned int idx);
    void push_back(const T& val);
    unsigned int getSize() const;
private:
    void resize(unsigned int newCap);
};

#include "DynamicSafeArray.tpp"
