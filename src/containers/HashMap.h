#pragma once
#include <cmath>
#include <concepts>
#include <cstddef>
#include <functional>
#include <iterator>
#include <stdexcept>
#include <utility>
#include <vector>
#include <boost/container_hash/hash.hpp>
#include "List.h"

namespace suik {
template <typename K, typename V,
          typename Hash = boost::hash<K>,
          typename KeyEqual = std::equal_to<K>>
class HashMap {
public:
    using key_type = K;
    using mapped_type = V;
    using value_type = std::pair<const K, V>;
    using size_type = std::size_t;

private:
    using Bucket = List<value_type>;

public:
    template <bool Const>
    class BasicIterator {
    private:
        using Buckets = std::conditional_t<Const, const std::vector<Bucket>, std::vector<Bucket>>;
        using ListIt = std::conditional_t<Const, typename Bucket::const_iterator, typename Bucket::iterator>;

        Buckets* buckets_ = nullptr;
        size_type index_ = 0;
        ListIt it_;

        template <bool>
        friend class BasicIterator; 

    public:
        using value_type = HashMap::value_type;
        using difference_type = std::ptrdiff_t;
        using pointer = std::conditional_t<Const, const value_type*, value_type*>;
        using reference = std::conditional_t<Const, const value_type&, value_type&>;
        using iterator_category = std::forward_iterator_tag;

        BasicIterator() = default;
        BasicIterator(Buckets* buckets, size_type index, ListIt it)
            : buckets_(buckets), index_(index), it_(it) {
            skip_empty();
        }

        BasicIterator(const BasicIterator<false>& other)
        : buckets_(other.buckets_), index_(other.index_), it_(other.it_) {}

        reference operator*() const { return *it_; }
        pointer operator->() const { return &*it_; }

        BasicIterator& operator++() {
            ++it_;
            skip_empty();
            return *this;
        }
        BasicIterator operator++(int) {
            BasicIterator tmp = *this;
            ++(*this);
            return tmp;
        }

        friend bool operator==(const BasicIterator& a, const BasicIterator& b) {
            if (a.buckets_ != b.buckets_) return false;
            if (a.index_ != b.index_) return false;
            if (a.buckets_ == nullptr || a.index_ == a.buckets_->size()) return true;
                return a.it_ == b.it_;
        }
        friend bool operator!=(const BasicIterator& a, const BasicIterator& b) {
            return !(a == b);
        }

    private:
        void skip_empty() {
            while (buckets_ != nullptr && index_ < buckets_->size()
                   && it_ == (*buckets_)[index_].end()) {
                ++index_;
                if (index_ < buckets_->size()) {
                    it_ = (*buckets_)[index_].begin();
                }
            }
        }
    };

    using iterator = BasicIterator<false>;
    using const_iterator = BasicIterator<true>;

    HashMap() : buckets_(8) {}

    explicit HashMap(size_type bucket_count)
        : buckets_(bucket_count == 0 ? 1 : bucket_count) {}

    HashMap(const HashMap& other) = default;
    HashMap& operator=(const HashMap& other) = default;
    ~HashMap() = default;

    HashMap(HashMap&& other) noexcept
        : buckets_(std::move(other.buckets_)), size_(other.size_),
          max_load_factor_(other.max_load_factor_) {
        other.buckets_ = std::vector<Bucket>(1); 
        other.size_ = 0;
    }

    HashMap& operator=(HashMap&& other) noexcept {
        if (this != &other) {
            buckets_ = std::move(other.buckets_);
            size_ = other.size_;
            max_load_factor_ = other.max_load_factor_;
            other.buckets_ = std::vector<Bucket>(1);
            other.size_ = 0;
        }
        return *this;
    }


    bool empty() const noexcept { return size_ == 0; }
    size_type size() const noexcept { return size_; }
    size_type bucket_count() const noexcept { return buckets_.size(); }

    float load_factor() const noexcept {
        return static_cast<float>(size_) / static_cast<float>(buckets_.size());
    }
    float max_load_factor() const noexcept { return max_load_factor_; }
    void max_load_factor(float value) {
        if (value <= 0.0f) throw std::invalid_argument("max_load_factor must be > 0");
        max_load_factor_ = value;
        if (load_factor() > max_load_factor_) {
            rehash(0);
        }
    }

    iterator begin() { return iterator(&buckets_, 0, buckets_[0].begin()); }
    iterator end() { return iterator(&buckets_, buckets_.size(), typename Bucket::iterator()); }
    const_iterator begin() const { return const_iterator(&buckets_, 0, buckets_[0].begin()); }
    const_iterator end() const {
        return const_iterator(&buckets_, buckets_.size(), typename Bucket::const_iterator());
    }
    const_iterator cbegin() const { return begin(); }
    const_iterator cend() const { return end(); }


    iterator find(const K& key) {
        size_type idx = bucket_index(key);
        for (auto it = buckets_[idx].begin(); it != buckets_[idx].end(); ++it) {
            if (key_equal_(it->first, key)) {
                return iterator(&buckets_, idx, it);
            }
        }
        return end();
    }

    const_iterator find(const K& key) const {
        size_type idx = bucket_index(key);
        const Bucket& bucket = buckets_[idx];
        for (auto it = bucket.begin(); it != bucket.end(); ++it) {
            if (key_equal_(it->first, key)) {
                return const_iterator(&buckets_, idx, it);
            }
        }
        return end();
    }

    size_type count(const K& key) const { return find(key) != end() ? 1 : 0; }

    V& at(const K& key) {
        iterator it = find(key);
        if (it == end()) throw std::out_of_range("HashMap::at: key not found");
        return it->second;
    }
    const V& at(const K& key) const {
        const_iterator it = find(key);
        if (it == end()) throw std::out_of_range("HashMap::at: key not found");
        return it->second;
    }


    std::pair<iterator, bool> insert(const K& key, const V& value) {
        iterator existing = find(key);
        if (existing != end()) {
            return {existing, false};
        }
        if (static_cast<float>(size_ + 1) > max_load_factor_ * static_cast<float>(buckets_.size())) {
            rehash(buckets_.size() * 2);
        }
        size_type idx = bucket_index(key);
        buckets_[idx].push_back(value_type(key, value));
        ++size_;
        auto last = buckets_[idx].end();
        --last;
        return {iterator(&buckets_, idx, last), true};
    }

    V& operator[](const K& key) {
        iterator it = find(key);
        if (it != end()) {
            return it->second;
        }
        return insert(key, V()).first->second;
    }


    size_type erase(const K& key) {
        Bucket& bucket = buckets_[bucket_index(key)];
        for (auto it = bucket.begin(); it != bucket.end(); ++it) {
            if (key_equal_(it->first, key)) {
                bucket.erase(it);
                --size_;
                return 1;
            }
        }
        return 0;
    }

    void clear() {
        for (Bucket& bucket : buckets_) {
            bucket.clear();
        }
        size_ = 0;
    }


    void rehash(size_type count) {
        size_type needed = static_cast<size_type>(
            std::ceil(static_cast<float>(size_) / max_load_factor_));
        if (count < needed) count = needed;
        if (count == 0) count = 1;
        if (count == buckets_.size()) return;

        std::vector<Bucket> new_buckets(count);
        for (Bucket& old_bucket : buckets_) {
            for (const value_type& kv : old_bucket) {
                new_buckets[hasher_(kv.first) % count].push_back(kv);
            }
        }
        buckets_ = std::move(new_buckets);
    }

    void reserve(size_type count) {
        rehash(static_cast<size_type>(std::ceil(static_cast<float>(count) / max_load_factor_)));
    }

private:
    size_type bucket_index(const K& key) const {
        return hasher_(key) % buckets_.size();
    }

    std::vector<Bucket> buckets_;
    size_type size_ = 0;
    float max_load_factor_ = 1.0f;
    Hash hasher_{};
    KeyEqual key_equal_{};
};
}