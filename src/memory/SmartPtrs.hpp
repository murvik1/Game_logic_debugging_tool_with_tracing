#pragma once

#include <atomic>
#include <cstddef>
#include <utility>

namespace suik {

template <typename T>
struct DefaultDelete {
    constexpr DefaultDelete() noexcept = default;
    void operator()(T* ptr) const noexcept {
        delete ptr;
    }
};

template <typename T, typename Deleter = DefaultDelete<T>>
class UniquePtr {
public:
    constexpr UniquePtr() noexcept = default;
    explicit UniquePtr(T* ptr, Deleter del = Deleter{}) noexcept
        : ptr_(ptr), deleter_(std::move(del)) {}

    ~UniquePtr() noexcept {
        reset();
    }

    UniquePtr(const UniquePtr&) = delete;
    UniquePtr& operator=(const UniquePtr&) = delete;

    UniquePtr(UniquePtr&& other) noexcept
        : ptr_(other.release()), deleter_(std::move(other.deleter_)) {}

    UniquePtr& operator=(UniquePtr&& other) noexcept {
        if (this != &other) {
            reset(other.release());
            deleter_ = std::move(other.deleter_);
        }
        return *this;
    }

    [[nodiscard]] T* get() const noexcept { return ptr_; }
    [[nodiscard]] T& operator*() const noexcept { return *ptr_; }
    [[nodiscard]] T* operator->() const noexcept { return ptr_; }
    [[nodiscard]] explicit operator bool() const noexcept { return ptr_ != nullptr; }

    T* release() noexcept {
        T* tmp = ptr_;
        ptr_ = nullptr;
        return tmp;
    }

    void reset(T* ptr = nullptr) noexcept {
        if (ptr_ != nullptr) {
            deleter_(ptr_);
        }
        ptr_ = ptr;
    }

private:
    T* ptr_{nullptr};
    Deleter deleter_{};
};

template <typename T>
class SharedPtr {
private:
    struct ControlBlock {
        T* ptr;
        std::atomic<std::size_t> strong_count{1};

        explicit ControlBlock(T* p) noexcept : ptr(p) {}
        ~ControlBlock() noexcept { delete ptr; }
    };

public:
    constexpr SharedPtr() noexcept = default;

    explicit SharedPtr(T* ptr)
        : ctrl_(ptr != nullptr ? new ControlBlock(ptr) : nullptr) {}

    SharedPtr(const SharedPtr& other) noexcept : ctrl_(other.ctrl_) {
        if (ctrl_ != nullptr) {
            ctrl_->strong_count.fetch_add(1, std::memory_order_relaxed);
        }
    }

    SharedPtr(SharedPtr&& other) noexcept : ctrl_(other.ctrl_) {
        other.ctrl_ = nullptr;
    }

    SharedPtr& operator=(const SharedPtr& other) noexcept {
        if (this != &other) {
            release();
            ctrl_ = other.ctrl_;
            if (ctrl_ != nullptr) {
                ctrl_->strong_count.fetch_add(1, std::memory_order_relaxed);
            }
        }
        return *this;
    }

    SharedPtr& operator=(SharedPtr&& other) noexcept {
        if (this != &other) {
            release();
            ctrl_ = other.ctrl_;
            other.ctrl_ = nullptr;
        }
        return *this;
    }

    ~SharedPtr() noexcept {
        release();
    }

    [[nodiscard]] T* get() const noexcept { return ctrl_ != nullptr ? ctrl_->ptr : nullptr; }
    [[nodiscard]] T& operator*() const noexcept { return *ctrl_->ptr; }
    [[nodiscard]] T* operator->() const noexcept { return ctrl_->ptr; }
    [[nodiscard]] std::size_t use_count() const noexcept {
        return ctrl_ != nullptr ? ctrl_->strong_count.load(std::memory_order_acquire) : 0;
    }

private:
    void release() noexcept {
        if (ctrl_ != nullptr &&
            ctrl_->strong_count.fetch_sub(1, std::memory_order_acq_rel) == 1) {
            delete ctrl_;
        }
        ctrl_ = nullptr;
    }

    ControlBlock* ctrl_{nullptr};
};

}
