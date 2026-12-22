#pragma once
#include "suik/Concepts.hpp"

#include <cstddef>
#include <iterator>
#include <memory>
#include <type_traits>

namespace suik {

template <typename T>
struct LNode;

template <typename T, AllocatorType Alloc = std::allocator<T>>
class List;

template <typename T, AllocatorType Alloc = std::allocator<std::remove_const_t<T>>>
class ListIterator {
private:
    using Type_ = std::remove_const_t<T>;
    using Node = LNode<Type_>;

    Node* node_ = nullptr;
    const List<Type_, Alloc>* list_ = nullptr;

    template <typename, AllocatorType>
    friend class List;
    template <typename, AllocatorType>
    friend class ListIterator;

public:
    using value_type = Type_;
    using difference_type = std::ptrdiff_t;
    using pointer = T*;
    using reference = T&;
    using iterator_category = std::bidirectional_iterator_tag;

    ListIterator() = default;
    ListIterator(Node* node, const List<Type_, Alloc>* list) : node_(node), list_(list) {}

    template <typename U, typename = std::enable_if_t<std::is_convertible_v<U*, T*>>>
    ListIterator(const ListIterator<U, Alloc>& other) : node_(other.node_), list_(other.list_) {}

    reference operator*() const noexcept { return node_->value; }
    pointer operator->() const noexcept { return &node_->value; }

    ListIterator& operator++() noexcept {
        node_ = node_->next;
        return *this;
    }

    ListIterator operator++(int) noexcept {
        ListIterator tmp = *this;
        ++(*this);
        return tmp;
    }

    ListIterator& operator--() noexcept {
        if (node_ == nullptr) {
            node_ = list_->tail_;
        } else {
            node_ = node_->prev;
        }
        return *this;
    }

    ListIterator operator--(int) noexcept {
        ListIterator tmp = *this;
        --(*this);
        return tmp;
    }

    friend bool operator==(const ListIterator& a, const ListIterator& b) noexcept {
        return a.node_ == b.node_;
    }

    friend bool operator!=(const ListIterator& a, const ListIterator& b) noexcept {
        return a.node_ != b.node_;
    }
};

}
