#pragma once
#include "suik/Concepts.hpp"
#include "VectorIterator.h"

#include <concepts>
#include <cstddef>
#include <memory>
#include <new>
#include <stdexcept>
#include <utility>

namespace suik {

template <std::movable T, AllocatorType Alloc = std::allocator<T>>
class Vector {
public:
    using iterator = VectorIterator<T>;
    using const_iterator = VectorIterator<const T>;
    using value_type = T;
    using allocator_type = Alloc;
    using size_type = std::size_t;
    using reference = T&;
    using const_reference = const T&;

    Vector() = default;

    ~Vector() {
        clear();
        if (data_ != nullptr) {
            std::allocator_traits<Alloc>::deallocate(alloc_, data_, capacity_);
        }
    }

    void reserve(size_type new_cap) {
        if (new_cap <= capacity_) return;
        T* new_data = std::allocator_traits<Alloc>::allocate(alloc_, new_cap);
        for (size_type i = 0; i < size_; ++i) {
            std::allocator_traits<Alloc>::construct(alloc_, new_data + i, std::move(data_[i]));
            std::allocator_traits<Alloc>::destroy(alloc_, data_ + i);
        }
        if (data_ != nullptr) {
            std::allocator_traits<Alloc>::deallocate(alloc_, data_, capacity_);
        }
        data_ = new_data;
        capacity_ = new_cap;
    }

    void clear() noexcept {
        for (size_type i = 0; i < size_; ++i) {
            std::allocator_traits<Alloc>::destroy(alloc_, data_ + i);
        }
        size_ = 0;
    }

    template <typename... Args>
    reference emplace_back(Args&&... args) {
        if (size_ == capacity_) {
            reserve(capacity_ == 0 ? 4 : capacity_ * 2);
        }
        std::allocator_traits<Alloc>::construct(alloc_, data_ + size_, std::forward<Args>(args)...);
        return data_[size_++];
    }

    void push_back(const T& value) {
        if (size_ == capacity_) {
            T copy = value;
            reserve(capacity_ == 0 ? 4 : capacity_ * 2);
            std::allocator_traits<Alloc>::construct(alloc_, data_ + size_, std::move(copy));
        } else {
            std::allocator_traits<Alloc>::construct(alloc_, data_ + size_, value);
        }
        ++size_;
    }

    void push_back(T&& value) {
        emplace_back(std::move(value));
    }

    T pop_back() {
        if (size_ == 0) throw std::out_of_range("pop_back on empty Vector");
        --size_;
        T value = std::move(data_[size_]);
        std::allocator_traits<Alloc>::destroy(alloc_, data_ + size_);
        return value;
    }

    void resize(size_type new_size) {
        if (size_ > new_size) {
            for (size_type i = new_size; i < size_; ++i) {
                std::allocator_traits<Alloc>::destroy(alloc_, data_ + i);
            }
        } else if (new_size > size_) {
            reserve(new_size);
            for (size_type i = size_; i < new_size; ++i) {
                std::allocator_traits<Alloc>::construct(alloc_, data_ + i);
            }
        }
        size_ = new_size;
    }

    size_type size() const noexcept { return size_; }
    size_type capacity() const noexcept { return capacity_; }
    bool empty() const noexcept { return size_ == 0; }

    reference operator[](size_type i) noexcept { return data_[i]; }
    const_reference operator[](size_type i) const noexcept { return data_[i]; }

    reference at(size_type i) {
        if (i >= size_) throw std::out_of_range("Vector::at: index out of range");
        return data_[i];
    }
    const_reference at(size_type i) const {
        if (i >= size_) throw std::out_of_range("Vector::at: index out of range");
        return data_[i];
    }

    reference front() {
        if (empty()) throw std::out_of_range("Vector::front: vector is empty");
        return data_[0];
    }
    const_reference front() const {
        if (empty()) throw std::out_of_range("Vector::front: vector is empty");
        return data_[0];
    }
    reference back() {
        if (empty()) throw std::out_of_range("Vector::back: vector is empty");
        return data_[size_ - 1];
    }
    const_reference back() const {
        if (empty()) throw std::out_of_range("Vector::back: vector is empty");
        return data_[size_ - 1];
    }

    Vector(const Vector& other) {
        reserve(other.size_);
        for (size_type i = 0; i < other.size_; ++i) {
            std::allocator_traits<Alloc>::construct(alloc_, data_ + i, other.data_[i]);
        }
        size_ = other.size_;
    }

    Vector(Vector&& other) noexcept
        : data_(other.data_), size_(other.size_), capacity_(other.capacity_),
          alloc_(std::move(other.alloc_)) {
        other.data_ = nullptr;
        other.size_ = 0;
        other.capacity_ = 0;
    }

    Vector& operator=(const Vector& other) {
        if (this != &other) {
            Vector tmp(other);
            swap(tmp);
        }
        return *this;
    }

    void swap(Vector& other) noexcept {
        std::swap(data_, other.data_);
        std::swap(size_, other.size_);
        std::swap(capacity_, other.capacity_);
        std::swap(alloc_, other.alloc_);
    }

    Vector& operator=(Vector&& other) noexcept {
        if (this != &other) {
            clear();
            if (data_ != nullptr) {
                std::allocator_traits<Alloc>::deallocate(alloc_, data_, capacity_);
            }
            data_ = other.data_;
            size_ = other.size_;
            capacity_ = other.capacity_;
            alloc_ = std::move(other.alloc_);
            other.data_ = nullptr;
            other.size_ = 0;
            other.capacity_ = 0;
        }
        return *this;
    }

    iterator begin() noexcept { return iterator(data_); }
    iterator end() noexcept { return iterator(data_ + size_); }
    const_iterator begin() const noexcept { return const_iterator(data_); }
    const_iterator end() const noexcept { return const_iterator(data_ + size_); }

private:
    T* data_ = nullptr;
    size_type size_ = 0;
    size_type capacity_ = 0;
    [[no_unique_address]] Alloc alloc_{};
};

}
