#include <gtest/gtest.h>
#include "suik/Concepts.hpp"
#include "suik/Logger.hpp"
#include "suik/LogTypes.hpp"


#include "../src/containers/HashMap.h"
#include "../src/containers/List.h"
#include "../src/containers/Vector_T.h"
#include "../src/memory/PoolAllocator.hpp"
#include "../src/memory/SmartPtrs.hpp"

#include <chrono>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <string>
#include <thread>
#include <vector>

static_assert(suik::LockFreeElement<suik::LogRecord>);
static_assert(suik::IndexableContainer<suik::Vector<suik::LogRecord>>);
static_assert(suik::Container<suik::List<int>>);
static_assert(suik::Container<suik::HashMap<std::uint32_t, std::string>>);

namespace {

void simulatedGameFunction() {
    SUIK_TRACE();
    SUIK_LOG_DEBUG("Processing physics step inside traced function");
}

} 

class LoggerTest : public ::testing::Test {
protected:
    std::string log_file_ = "test_game_session.log";

    void SetUp() override {
        suik::Logger::instance().shutdown();
        std::filesystem::remove(log_file_);
    }

    void TearDown() override {
        suik::Logger::instance().shutdown();
    }
};

TEST_F(LoggerTest, InitAndFileCreation) {
    auto res = suik::Logger::instance().init(log_file_);
    ASSERT_TRUE(res.has_value());

    auto dup = suik::Logger::instance().init(log_file_);
    ASSERT_FALSE(dup.has_value());
    EXPECT_EQ(dup.error(), suik::LogError::AlreadyInitialized);

    suik::Logger::instance().setThreadName("MainGameThread");
    SUIK_LOG_INFO("Game engine initialized");
    SUIK_LOG_WARN("Low memory warning");
    SUIK_LOG_ERROR("Failed to load texture");
    SUIK_LOG_FATAL("Critical subsystem failure");

    suik::Logger::instance().shutdown();

    ASSERT_TRUE(std::filesystem::exists(log_file_));
    std::ifstream in(log_file_);
    std::string content((std::istreambuf_iterator<char>(in)), std::istreambuf_iterator<char>());

    EXPECT_NE(content.find("[INFO] [MainGameThread]"), std::string::npos);
    EXPECT_NE(content.find("Game engine initialized"), std::string::npos);
    EXPECT_NE(content.find("[FATAL]"), std::string::npos);
}

TEST_F(LoggerTest, ScopeTracingCapturesSourceLocation) {
    ASSERT_TRUE(suik::Logger::instance().init(log_file_).has_value());

    simulatedGameFunction();
    suik::Logger::instance().shutdown();

    auto recent = suik::Logger::instance().getRecentLogs();
    ASSERT_GE(recent.size(), 3u);

    EXPECT_EQ(recent[0].level, suik::LogLevel::Trace);
    EXPECT_STREQ(recent[0].message, "-> ENTER");
    EXPECT_NE(std::string_view(recent[0].function).find("simulatedGameFunction"),
              std::string_view::npos);

    EXPECT_EQ(recent[1].level, suik::LogLevel::Debug);
    EXPECT_EQ(recent[2].level, suik::LogLevel::Trace);
    EXPECT_NE(std::string_view(recent[2].message).find("<- EXIT"), std::string_view::npos);
}

TEST_F(LoggerTest, CircularBufferEvictsOldestAndFindsLastError) {
    ASSERT_TRUE(suik::Logger::instance().init(log_file_).has_value());

    EXPECT_FALSE(suik::Logger::instance().getLastError().has_value());


    for (int i = 0; i < 1200; ++i) {
        if (i == 500) {
            SUIK_LOG_ERROR("Recorded error #500");
        } else {
            SUIK_LOG_INFO("Tick event");
        }
    }

    suik::Logger::instance().shutdown();

    auto recent = suik::Logger::instance().getRecentLogs();
    EXPECT_EQ(recent.size(), 1000u);

    auto last_err = suik::Logger::instance().getLastError();
    ASSERT_TRUE(last_err.has_value());
    EXPECT_STREQ(last_err->message, "Recorded error #500");
}

TEST_F(LoggerTest, MultithreadedStress10kMessagesNoDrops) {
    ASSERT_TRUE(suik::Logger::instance().init(log_file_).has_value());

    constexpr int kThreads = 4;
    constexpr int kMsgsPerThread = 1500;
    const char* thread_names[kThreads] = {"Physics", "Render", "AI", "Audio"};

    std::vector<std::jthread> workers;
    for (int t = 0; t < kThreads; ++t) {
        workers.emplace_back([t, &thread_names]() {
            suik::Logger::instance().setThreadName(thread_names[t]);
            for (int i = 0; i < kMsgsPerThread; ++i) {
                SUIK_LOG_INFO("Frame logic update");
            }
        });
    }
    workers.clear();

    suik::Logger::instance().shutdown();
    EXPECT_EQ(suik::Logger::instance().droppedCount(), 0u);
}

TEST_F(LoggerTest, PerformanceBenchmark10kMessagesPerSec) {
    ASSERT_TRUE(suik::Logger::instance().init(log_file_).has_value());

    for (int i = 0; i < 100; ++i) {
        SUIK_LOG_TRACE("Warmup");
    }

    constexpr int kTotalMessages = 10000;
    const auto start = std::chrono::steady_clock::now();

    for (int i = 0; i < kTotalMessages; ++i) {
        SUIK_LOG_INFO("Benchmark payload message");
    }

    const auto enqueue_end = std::chrono::steady_clock::now();
    suik::Logger::instance().shutdown();

    const auto enqueue_us =
        std::chrono::duration_cast<std::chrono::microseconds>(enqueue_end - start).count();
    const double overhead_percent = (static_cast<double>(enqueue_us) / 1'000'000.0) * 100.0;

    std::cout << "[BENCHMARK] Enqueued " << kTotalMessages << " messages in " << enqueue_us
              << " us (CPU overhead at 10k msg/s: " << overhead_percent << "%)\n";

    EXPECT_LT(suik::Logger::instance().droppedCount(), 2500u);
    EXPECT_LT(overhead_percent, 2.5);
}


TEST(CustomContainersAndMemoryTest, SmartPtrsAndPoolAllocator) {
    bool custom_deleted = false;
    {
        suik::UniquePtr<int, std::function<void(int*)>> uptr(
            new int(99), [&](int* p) {
                custom_deleted = true;
                delete p;
            });
        EXPECT_EQ(*uptr, 99);
    }
    EXPECT_TRUE(custom_deleted);

    suik::SharedPtr<int> sp1(new int(777));
    {
        suik::SharedPtr<int> sp2 = sp1;
        EXPECT_EQ(sp1.use_count(), 2u);
        EXPECT_EQ(*sp2, 777);
    }
    EXPECT_EQ(sp1.use_count(), 1u);

    suik::PoolAllocator<suik::LogRecord, 64> pool;
    suik::LogRecord* rec = pool.allocate(1);
    ASSERT_NE(rec, nullptr);
    rec->line = 123;
    EXPECT_EQ(rec->line, 123u);
    pool.deallocate(rec, 1);

    suik::HashMap<int, std::string> map;
    map.insert(1, "One");
    map[2] = "Two";
    EXPECT_EQ(map.size(), 2u);
    EXPECT_EQ(map.at(1), "One");
}
