#pragma once

#include <concepts>
#include <cstddef>
#include <iterator>
#include <type_traits>

namespace suik {


template <typename T>
concept LockFreeElement = std::is_trivially_copyable_v<T> &&
                          std::is_trivially_destructible_v<T> &&
                          std::default_initializable<T>;

template <typename T>
concept PoolableElement = !std::is_void_v<T> && (sizeof(T) > 0);

template <typename A>
concept AllocatorType = requires(A a, typename A::value_type* ptr, std::size_t n) {
    typename A::value_type;
    { a.allocate(n) } -> std::same_as<typename A::value_type*>;
    { a.deallocate(ptr, n) };
};

template <typename C>
concept Container = requires(C c, const C cc) {
    typename C::value_type;
    typename C::iterator;
    typename C::const_iterator;
    { c.begin() } -> std::same_as<typename C::iterator>;
    { c.end() } -> std::same_as<typename C::iterator>;
    { cc.begin() } -> std::same_as<typename C::const_iterator>;
    { cc.end() } -> std::same_as<typename C::const_iterator>;
    { cc.size() } -> std::convertible_to<std::size_t>;
    { cc.empty() } -> std::convertible_to<bool>;
};


template <typename C>
concept IndexableContainer = Container<C> && requires(C c, std::size_t i) {
    { c[i] } -> std::same_as<typename C::value_type&>;
    requires std::random_access_iterator<typename C::iterator>;
};

}