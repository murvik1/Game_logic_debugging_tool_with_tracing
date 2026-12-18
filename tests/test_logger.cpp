#include <gtest/gtest.h>
#include "suik/Export.hpp"

namespace suik {
SUIK_API int ping() noexcept;
}

TEST(EnvironmentCheck, PingReturns42) {
    EXPECT_EQ(suik::ping(), 42);
}
