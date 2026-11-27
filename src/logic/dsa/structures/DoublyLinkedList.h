#pragma once

namespace dsa {

/**
 * @brief Heap-allocated doubly linked list supporting O(1) insertions and deletions at both ends and mid-list via Node*.
 * @tparam T Element type stored in each node.
 */
template <typename T>
class DoublyLinkedList {
public:
    /**
     * @brief Intrusive-friendly doubly-linked node holding payload and neighbor links.
     */
    struct Node {
        T data;
        Node* prev;
        Node* next;
        Node(const T& d, Node* p = nullptr, Node* n = nullptr) : data(d), prev(p), next(n) {}
    };

private:
    Node* head;
    Node* tail;
    unsigned int size;
public:
    /**
     * @brief Constructs an empty doubly linked list.
     * @complexity O(1) time and space.
     */
    DoublyLinkedList() : head(nullptr), tail(nullptr), size(0) {}

    /**
     * @brief Deallocates all nodes in the list.
     * @complexity O(N) time, O(1) auxiliary space.
     */
    ~DoublyLinkedList();

    DoublyLinkedList(const DoublyLinkedList&) = delete;
    DoublyLinkedList& operator=(const DoublyLinkedList&) = delete;

    /**
     * @brief Inserts a new element at the front of the list.
     * @param value Element value to insert.
     * @complexity O(1) time and space.
     */
    void push_front(const T& value);

    /**
     * @brief Inserts a new element at the back of the list.
     * @param value Element value to insert.
     * @complexity O(1) time and space.
     */
    void push_back(const T& value);

    /**
     * @brief Removes the first node in the list.
     * @throws std::out_of_range if the list is empty.
     * @complexity O(1) time and space.
     */
    void pop_front();

    /**
     * @brief Removes the last node in the list.
     * @throws std::out_of_range if the list is empty.
     * @complexity O(1) time and space.
     */
    void pop_back();

    /**
     * @brief Unlinks and deletes @p node in O(1) without array shifting, returning its successor.
     * @param node Valid node belonging to this list (nullptr safely returns nullptr).
     * @return Pointer to the node that followed @p node, or nullptr.
     * @complexity O(1) time and space.
     */
    Node* removeNode(Node* node);

    /**
     * @brief Deallocates every node in the list and resets size to zero.
     * @complexity O(N) time, O(1) auxiliary space.
     */
    void clear();

    /**
     * @brief Returns a pointer to the first node for O(N) forward traversal.
     * @return Head node pointer, or nullptr if empty.
     * @complexity O(1) time and space.
     */
    Node* getHead() const { return head; }

    /**
     * @brief Returns a mutable reference to the element at @p index, traversing from the closer end.
     * @param index Zero-based position in the list.
     * @return Reference to the element at @p index.
     * @throws std::out_of_range if @p index >= size.
     * @complexity O(N) worst-case time (at most N/2 steps), O(1) space.
     */
    T& at(unsigned int index);

    /**
     * @brief Returns a read-only reference to the element at @p index, traversing from the closer end.
     * @param index Zero-based position in the list.
     * @return Const reference to the element at @p index.
     * @throws std::out_of_range if @p index >= size.
     * @complexity O(N) worst-case time (at most N/2 steps), O(1) space.
     */
    const T& at(unsigned int index) const;

    /**
     * @brief Returns the number of nodes in the list.
     * @return Current element count.
     * @complexity O(1) time and space.
     */
    unsigned int getSize() const;

    /**
     * @brief Checks whether the list contains no nodes.
     * @return true if size == 0, false otherwise.
     * @complexity O(1) time and space.
     */
    bool empty() const;
};

} // namespace dsa

#include "DoublyLinkedList.tpp"
