#include <gtest/gtest.h>
#include "suik/Concepts.hpp"
#include "suik/Export.hpp"
#include "suik/LogTypes.hpp"

namespace suik {
SUIK_API int ping() noexcept;
}

static_assert(suik::LockFreeElement<suik::LogRecord>);

TEST(EnvironmentCheck, PingReturns42) {
    EXPECT_EQ(suik::ping(), 42);
}

TEST(LogTypesTest, ConstevalAndRuntimeLevelNames) {
    constexpr auto fatal_name = suik::levelToString(suik::LogLevel::Fatal);
    EXPECT_EQ(fatal_name, "FATAL");
    EXPECT_EQ(suik::levelToStringRuntime(suik::LogLevel::Warn), "WARN");
    EXPECT_EQ(sizeof(suik::LogRecord), 256u);
}