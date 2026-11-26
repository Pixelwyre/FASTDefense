#pragma once

namespace dsa {

/**
 * @brief Bounds-checked, geometrically resizing dynamic array implemented without STL containers.
 * @tparam T Element type stored in the array (must be default-constructible and movable).
 */
template <typename T>
class DynamicSafeArray {
    T* data;
    unsigned int size;
    unsigned int capacity;
public:
    /**
     * @brief Constructs an empty array with an initial capacity.
     * @param initCap Initial number of elements to allocate.
     * @complexity O(initCap) time, O(initCap) space.
     */
    DynamicSafeArray(unsigned int initCap = 10);

    /**
     * @brief Releases the heap-allocated element buffer.
     * @complexity O(N) time (element destruction), O(1) auxiliary space.
     */
    ~DynamicSafeArray();

    DynamicSafeArray(const DynamicSafeArray&) = delete; //prevents double free
    DynamicSafeArray& operator=(const DynamicSafeArray&) = delete;

    /**
     * @brief Move-constructs an array by transferring ownership of the buffer.
     * @param other Source array left in an empty state.
     * @complexity O(1) time and space.
     */
    DynamicSafeArray(DynamicSafeArray&& other) noexcept;

    /**
     * @brief Move-assigns an array by replacing its buffer with another's.
     * @param other Source array left in an empty state.
     * @return Reference to this array.
     * @complexity O(N) time (destroying existing elements), O(1) auxiliary space.
     */
    DynamicSafeArray& operator=(DynamicSafeArray&& other) noexcept;

    /**
     * @brief Returns a mutable reference to the element at @p idx with bounds checking.
     * @param idx Zero-based element index.
     * @return Reference to the element at @p idx.
     * @throws std::out_of_range if @p idx >= size.
     * @complexity O(1) time and space.
     */
    T& at(unsigned int idx);

    /**
     * @brief Returns a read-only reference to the element at @p idx with bounds checking.
     * @param idx Zero-based element index.
     * @return Const reference to the element at @p idx.
     * @throws std::out_of_range if @p idx >= size.
     * @complexity O(1) time and space.
     */
    const T& at(unsigned int idx) const;

    /**
     * @brief Appends a copy of @p val to the end, doubling capacity when full.
     * @param val Value to append.
     * @complexity O(1) amortized time, O(N) worst-case on resize.
     */
    void push_back(const T& val);

    /**
     * @brief Appends @p val by moving it into the end slot, doubling capacity when full.
     * @param val Rvalue to move-append.
     * @complexity O(1) amortized time, O(N) worst-case on resize.
     */
    void push_back(T&& val);

    /**
     * @brief Removes the last element without shrinking capacity.
     * @throws std::out_of_range if the array is empty.
     * @complexity O(1) time and space.
     */
    void pop_back();

    /**
     * @brief Returns the number of elements currently stored.
     * @return Current element count.
     * @complexity O(1) time and space.
     */
    unsigned int getSize() const;

    /**
     * @brief Checks whether the array contains zero elements.
     * @return true if size == 0, false otherwise.
     * @complexity O(1) time and space.
     */
    bool empty() const;
private:
    /**
     * @brief Reallocates internal storage to @p newCap and moves existing elements.
     * @param newCap New buffer capacity.
     * @complexity O(N) time and O(newCap) space.
     */
    void resize(unsigned int newCap);
};

} // namespace dsa

#include "DynamicSafeArray.tpp"
