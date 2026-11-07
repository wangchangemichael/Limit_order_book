#include "llme/order_id.hpp"
#include <gtest/gtest.h>

TEST(Smoketest, BasicArithmetic) { EXPECT_EQ(2 + 3, 5); }

TEST(OrderIdTest, RefuseZeros) {
        auto result = llme::OrderId::create_id(0);
        EXPECT_FALSE(result.has_value());
}

TEST(OrderIdTest, NonZeroId) {
        auto result = llme::OrderId::create_id(42);
        ASSERT_TRUE(result.has_value());
        ASSERT_TRUE(result->id() == 42);
}
