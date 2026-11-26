#pragma once

namespace dsa {

template <typename T>
class DoublyLinkedList {
    struct Node {
        T data;
        Node* prev;
        Node* next;
        Node(const T& d, Node* p = nullptr, Node* n = nullptr) : data(d), prev(p), next(n) {}
    };

    Node* head;
    Node* tail;
    unsigned int size;
public:
    DoublyLinkedList() : head(nullptr), tail(nullptr), size(0) {}
    ~DoublyLinkedList();
    DoublyLinkedList(const DoublyLinkedList&) = delete;
    DoublyLinkedList& operator=(const DoublyLinkedList&) = delete;

    void push_front(const T& value);
    void push_back(const T& value);
    void pop_front();
    void pop_back();
    T& at(unsigned int index);
    const T& at(unsigned int index) const;
    unsigned int getSize() const;
    bool empty() const;
};

} // namespace dsa

#include "DoublyLinkedList.tpp"
