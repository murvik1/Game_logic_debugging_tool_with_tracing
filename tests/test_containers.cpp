#include <gtest/gtest.h>

#include "suik/Concepts.hpp"
#include "suik/LogTypes.hpp"
#include "../src/containers/HashMap.h"
#include "../src/containers/List.h"
#include "../src/containers/Vector_T.h"
#include "../src/memory/PoolAllocator.hpp"
#include "../src/memory/SmartPtrs.hpp"

#include <chrono>
#include <functional>
#include <list>
#include <string>

static_assert(suik::LockFreeElement<suik::LogRecord>);
static_assert(suik::IndexableContainer<suik::Vector<int>>);
static_assert(suik::IndexableContainer<suik::Vector<suik::LogRecord, suik::PoolAllocator<suik::LogRecord>>>);
static_assert(suik::Container<suik::List<int>>);
static_assert(suik::Container<suik::HashMap<std::uint32_t, std::string>>);


template <suik::IndexableContainer C>
std::size_t sumFirstTwo(const C& container) {
    if (container.size() < 2) return 0;
    return static_cast<std::size_t>(container[0] + container[1]);
}

TEST(ContainersTest, VectorGeometricGrowthAndConcept) {
    suik::Vector<int> vec;
    const auto start = std::chrono::steady_clock::now();
    for (int i = 0; i < 100000; ++i) {
        vec.emplace_back(i);
    }
    const auto elapsed_ms = std::chrono::duration_cast<std::chrono::milliseconds>(
        std::chrono::steady_clock::now() - start).count();

    EXPECT_EQ(vec.size(), 100000u);
    EXPECT_EQ(sumFirstTwo(vec), 1u);
    EXPECT_LT(elapsed_ms, 50);
}

TEST(ContainersTest, ListAndHashMapOperations) {
    suik::List<int> list;
    list.push_back(10);
    list.push_front(5);
    list.push_back(20);
    EXPECT_EQ(list.size(), 3u);
    EXPECT_EQ(list.front(), 5);
    EXPECT_EQ(list.back(), 20);

    suik::HashMap<int, std::string> map;
    map.insert(1, "Physics");
    map[2] = "Render";
    EXPECT_EQ(map.size(), 2u);
    EXPECT_EQ(map.at(1), "Physics");
    EXPECT_EQ(map.at(2), "Render");
    EXPECT_EQ(map.erase(1), 1u);
    EXPECT_EQ(map.count(1), 0u);
}

TEST(MemoryTest, SmartPtrsAndPoolAllocatorWithStdList) {
    bool deleted = false;
    {
        suik::UniquePtr<int, std::function<void(int*)>> ptr(new int(42), [&](int* p) {
            deleted = true;
            delete p;
        });
        EXPECT_EQ(*ptr, 42);
    }
    EXPECT_TRUE(deleted);

    suik::SharedPtr<int> sp1(new int(100));
    {
        suik::SharedPtr<int> sp2 = sp1;
        EXPECT_EQ(sp1.use_count(), 2u);
    }
    EXPECT_EQ(sp1.use_count(), 1u);

   
    std::list<int, suik::PoolAllocator<int, 128>> pooled_list;
    for (int i = 0; i < 500; ++i) {
        pooled_list.push_back(i);
    }
    EXPECT_EQ(pooled_list.size(), 500u);
}
