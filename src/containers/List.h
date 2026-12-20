#pragma once
#include <cstddef>
#include <stdexcept>
#include <utility>
#include "ListIterator.h"


namespace suik {
template <typename T>
struct LNode {
    T value;
    LNode* prev = nullptr;
    LNode* next = nullptr;
};

template <typename T>
class List {
public:
    using value_type = T;
    using size_type = std::size_t;
    using reference = T&;
    using const_reference = const T&;
    using iterator = ListIterator<T>;
    using const_iterator = ListIterator<const T>;

private:
    using Node = LNode<T>;
    Node* head_ = nullptr;
    Node* tail_ = nullptr;
    size_type size_ = 0;

    template <typename>
    friend class ListIterator;

public:
    List() = default;

    List(const List& other) {
        for (const T& x : other) {
            push_back(x);
        }
    }

    List(List&& other) noexcept
        : head_(other.head_), tail_(other.tail_), size_(other.size_) {
        other.head_ = nullptr;
        other.tail_ = nullptr;
        other.size_ = 0;
    }

    List& operator=(const List& other) {
        if (this != &other) {
            List tmp(other);
            swap(tmp);
        }
        return *this;
    }


    List& operator=(List&& other) noexcept {
        if (this != &other) {
            clear();
            head_ = other.head_;
            tail_ = other.tail_;
            size_ = other.size_;
            other.head_ = nullptr;
            other.tail_ = nullptr;
            other.size_ = 0;
        }
        return *this;
    }

    ~List() {
        clear();
    }

    void swap(List& other) noexcept {
        std::swap(head_, other.head_);
        std::swap(tail_, other.tail_);
        std::swap(size_, other.size_);
    }

    bool empty() const noexcept { return size_ == 0; }
    size_type size() const noexcept { return size_; }

    reference front() {
        if (empty()) throw std::out_of_range("List::front: list is empty");
        return head_->value;
    }

    const_reference front() const {
        if (empty()) throw std::out_of_range("List::front: list is empty");
        return head_->value;
    }

    reference back() {
        if (empty()) throw std::out_of_range("List::back: list is empty");
        return tail_->value;
    }

    const_reference back() const {
        if (empty()) throw std::out_of_range("List::back: list is empty");
        return tail_->value;
    }

    void push_back(const T& value) {
        Node* newNode = new Node{value};
        if (size_ == 0) {
            head_ = newNode;
            tail_ = newNode;
        } 
        else {
            Node* oldLast = tail_;
            oldLast->next = newNode;
            newNode->prev = oldLast;
            tail_ = newNode;
        }
        ++size_;
    }

    void push_front(const T& value) {
        Node* newNode = new Node{value};
        if (size_ == 0) {
            head_ = newNode;
            tail_ = newNode;
        } 
        else {
            Node* oldFirst = head_;
            oldFirst->prev = newNode;
            newNode->next = oldFirst;
            head_ = newNode;
        }
        ++size_;
    }

    T pop_back() {
        if (empty()) throw std::out_of_range("List::pop_back: list is empty");
        Node* oldLast = tail_;
        T value = std::move(oldLast->value);

        if (size_ == 1) {
            head_ = nullptr;
            tail_ = nullptr;
        } 
        else {
            Node* newLast = oldLast->prev;
            newLast->next = nullptr;
            tail_ = newLast;
        }

        delete oldLast;
        --size_;
        return value;
    }

    T pop_front() {
        if (empty()) throw std::out_of_range("List::pop_front: list is empty");
        Node* oldFirst = head_;
        T value = std::move(oldFirst->value);

        if (size_ == 1) {
            head_ = nullptr;
            tail_ = nullptr;
        } 
        else {
            Node* newFirst = oldFirst->next;
            newFirst->prev = nullptr;
            head_ = newFirst;
        }

        delete oldFirst;
        --size_;
        return value;
    }

    iterator insert(const_iterator pos, const T& value) {
    Node* rightNode = pos.node_;
    if (rightNode == nullptr) {
        push_back(value);
        return iterator(tail_, this);
    }
    if (rightNode == head_) {
        push_front(value);
        return iterator(head_, this);
    }

    Node* leftNode = rightNode->prev;
    Node* newNode = new Node{value};

    newNode->prev = leftNode;
    newNode->next = rightNode;
    leftNode->next = newNode;
    rightNode->prev = newNode;

    ++size_;
    return iterator(newNode, this);
    }


    iterator erase(const_iterator pos) {
    Node* targetNode = pos.node_;
    if (targetNode == nullptr) {
        throw std::out_of_range("List::erase: end() iterator");
    }

    Node* rightNode = targetNode->next;

    if (targetNode == head_) {
        pop_front();
    } 
    else if (targetNode == tail_) {
        pop_back();
    } 
    else {
        Node* leftNode = targetNode->prev; 

        leftNode->next = rightNode;
        rightNode->prev = leftNode; 

        delete targetNode;
        --size_;
    }

    return iterator(rightNode, this);
}

    void clear() noexcept {
        Node* n = head_;
        while (n) {
            Node* next = n->next;
            delete n;
            n = next;
        }
        head_ = tail_ = nullptr;
        size_ = 0;
    }

    iterator begin() noexcept { return iterator(head_, this); }
    iterator end() noexcept { return iterator(nullptr, this); }
    const_iterator begin() const noexcept { return const_iterator(head_, this); }
    const_iterator end() const noexcept { return const_iterator(nullptr, this); }
    const_iterator cbegin() const noexcept { return begin(); }
    const_iterator cend() const noexcept { return end(); }


};
}
