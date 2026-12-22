#pragma once

#include "suik/Concepts.hpp"

#include <cstddef>
#include <mutex>
#include <new>
#include <vector>

namespace suik {

template <PoolableElement T, std::size_t BlockSize = 1024>
class PoolAllocator {
public:
    using value_type = T;

    template <typename U>
    struct rebind {
        using other = PoolAllocator<U, BlockSize>;
    };

    PoolAllocator() = default;

    template <typename U>
    PoolAllocator(const PoolAllocator<U, BlockSize>&) noexcept {}

    PoolAllocator(const PoolAllocator&) noexcept {}
    PoolAllocator& operator=(const PoolAllocator&) noexcept { return *this; }

    ~PoolAllocator() {
        std::lock_guard<std::mutex> lock(pool_mutex_);
        for (void* chunk : chunks_) {
            ::operator delete(chunk, std::align_val_t{alignof(Slot)});
        }
    }

    [[nodiscard]] T* allocate(std::size_t n) {
        if (n != 1) {
            return static_cast<T*>(::operator new(n * sizeof(T), std::align_val_t{alignof(T)}));
        }
        std::lock_guard<std::mutex> lock(pool_mutex_);
        if (free_list_ == nullptr) {
            allocateBlock();
        }
        Slot* slot = free_list_;
        free_list_ = free_list_->next;
        return reinterpret_cast<T*>(slot);
    }

    void deallocate(T* ptr, std::size_t n) noexcept {
        if (ptr == nullptr) return;
        if (n != 1) {
            ::operator delete(ptr, std::align_val_t{alignof(T)});
            return;
        }
        std::lock_guard<std::mutex> lock(pool_mutex_);
        auto* slot = reinterpret_cast<Slot*>(ptr);
        slot->next = free_list_;
        free_list_ = slot;
    }

    template <typename U, std::size_t OtherBlock>
    bool operator==(const PoolAllocator<U, OtherBlock>&) const noexcept {
        return true;
    }

private:
    union Slot {
        alignas(T) std::byte storage[sizeof(T)];
        Slot* next;
    };

    void allocateBlock() {
        auto* block = static_cast<Slot*>(
            ::operator new(sizeof(Slot) * BlockSize, std::align_val_t{alignof(Slot)}));
        chunks_.push_back(block);
        for (std::size_t i = 0; i < BlockSize; ++i) {
            block[i].next = free_list_;
            free_list_ = &block[i];
        }
    }

    Slot* free_list_{nullptr};
    std::vector<void*> chunks_;
    mutable std::mutex pool_mutex_;
};

static_assert(AllocatorType<PoolAllocator<int>>);

} 
