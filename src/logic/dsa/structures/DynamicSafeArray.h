#pragma once

namespace dsa {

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
    DynamicSafeArray(DynamicSafeArray&& other) noexcept;
    DynamicSafeArray& operator=(DynamicSafeArray&& other) noexcept;

    T& at(unsigned int idx);
    const T& at(unsigned int idx) const;
    void push_back(const T& val);
    void push_back(T&& val);
    void pop_back();
    unsigned int getSize() const;
    bool empty() const;
private:
    void resize(unsigned int newCap);
};

} // namespace dsa

#include "DynamicSafeArray.tpp"
