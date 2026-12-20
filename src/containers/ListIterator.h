#pragma once
#include <cstddef>
#include <iterator>
#include <type_traits>


namespace suik {
template <typename T>
struct LNode;

template <typename T>
class List;

template <typename T>
class ListIterator {
private:
    using Type_ = std::remove_const_t<T>;
    using Node = LNode<Type_>;

    Node* node_ = nullptr;
    const List<Type_>* list_ = nullptr;

    friend class List<Type_>;
    template <typename U>
    friend class ListIterator;

public:
    using value_type = Type_;
    using difference_type = std::ptrdiff_t;
    using pointer = T*;
    using reference = T&;
    using iterator_category = std::bidirectional_iterator_tag;

    ListIterator() = default;
    ListIterator(Node* node, const List<Type_>* list) : node_(node), list_(list) {}

    template <typename U, typename = std::enable_if_t<std::is_convertible_v<U*, T*>>>
    ListIterator(const ListIterator<U>& other) : node_(other.node_), list_(other.list_) {}

    reference operator*() const { return node_->value; }
    pointer operator->() const { return &node_->value; }

    ListIterator& operator++() {
        node_ = node_->next;
        return *this;
    }

    ListIterator operator++(int) {
        ListIterator tmp = *this;
        ++(*this);
        return tmp;
    }

    ListIterator& operator--() {
        if (node_ == nullptr) {  
            node_ = list_->tail_;
        } else {
            node_ = node_->prev;
        }
        return *this;
    }

    ListIterator operator--(int) {
        ListIterator tmp = *this;
        --(*this);
        return tmp;
    }

    friend bool operator==(const ListIterator& a, const ListIterator& b) {
        return a.node_ == b.node_;
    }

    friend bool operator!=(const ListIterator& a, const ListIterator& b) {
        return a.node_ != b.node_;
    }
};
}