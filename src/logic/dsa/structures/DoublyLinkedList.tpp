#pragma once

#include <stdexcept>
#include "DoublyLinkedList.h"

namespace dsa {

template <typename T>
DoublyLinkedList<T>::~DoublyLinkedList() {
    while (head) {
        Node* next = head->next;
        delete head;
        head = next;
    }
    tail = nullptr;
    size = 0;
}

template <typename T>
void DoublyLinkedList<T>::push_front(const T& value) {
    Node* node = new Node(value, nullptr, head);
    if (head) head->prev = node;
    else tail = node;
    head = node;
    ++size;
}

template <typename T>
void DoublyLinkedList<T>::push_back(const T& value) {
    Node* node = new Node(value, tail, nullptr);
    if (tail) tail->next = node;
    else head = node;
    tail = node;
    ++size;
}

template <typename T>
void DoublyLinkedList<T>::pop_front() {
    if (!head) throw std::out_of_range("pop_front on empty list");
    Node* old = head;
    head = head->next;
    if (head) head->prev = nullptr;
    else tail = nullptr;
    delete old;
    --size;
}

template <typename T>
void DoublyLinkedList<T>::pop_back() {
    if (!tail) throw std::out_of_range("pop_back on empty list");
    Node* old = tail;
    tail = tail->prev;
    if (tail) tail->next = nullptr;
    else head = nullptr;
    delete old;
    --size;
}

template <typename T>
T& DoublyLinkedList<T>::at(unsigned int index) {
    if (index >= size) throw std::out_of_range("Index out of range.");
    if (index < size/2) {
        Node* curr = head;
        for (unsigned int i = 0; i < index; ++i) curr = curr->next;
        return curr->data;
    }
    Node* curr = tail;
    for (unsigned int i = size - 1; i > index; --i) curr = curr->prev;
    return curr->data;
}

template <typename T>
const T& DoublyLinkedList<T>::at(unsigned int index) const {
    if (index >= size) throw std::out_of_range("Index out of range.");
    if (index < size/2) {
        Node* curr = head;
        for (unsigned int i = 0; i < index; ++i) curr = curr->next;
        return curr->data;
    }
    Node* curr = tail;
    for (unsigned int i = size - 1; i > index; --i) curr = curr->prev;
    return curr->data;
}

template <typename T>
unsigned int DoublyLinkedList<T>::getSize() const {
    return size;
}

template <typename T>
bool DoublyLinkedList<T>::empty() const {
    return size == 0;
}

} // namespace dsa
