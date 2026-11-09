#include "llme/order_id.hpp"
#include "llme/price.hpp"
#include <gtest/gtest.h>
#include <limits>
#include <type_traits>

TEST(Smoketest, BasicArithmetic) { EXPECT_EQ(2 + 3, 5); }

TEST(OrderIdTest, RefuseZeros) {
        auto result = llme::OrderId::create_id(0);
        EXPECT_FALSE(result.has_value());
}

TEST(OrderIdTest, NonZeroId) {
        auto result = llme::OrderId::create_id(42);
        ASSERT_TRUE(result.has_value());
        EXPECT_EQ(result->id(), 42);
}

TEST(OrderIdTest, EqualIdTest) {
        auto result1 = llme::OrderId::create_id(42);
        auto result2 = llme::OrderId::create_id(43);
        auto result3 = llme::OrderId::create_id(42);
        ASSERT_TRUE(result1.has_value());
        ASSERT_TRUE(result2.has_value());
        ASSERT_TRUE(result3.has_value());

        EXPECT_FALSE(*result1 == *result2);
        EXPECT_EQ(*result1, *result3);
}

TEST(OrderIdTest, CheckLegitMinBoudaries) {
        auto result_min = llme::OrderId::create_id(1);

        ASSERT_TRUE(result_min.has_value());

        EXPECT_EQ(result_min->id(), 1);
}

TEST(OrderIdTest, CheckLegitMaxBoudaries) {
        auto result_max = llme::OrderId::create_id(std::numeric_limits<std::uint64_t>::max());

        ASSERT_TRUE(result_max.has_value());

        EXPECT_EQ(result_max->id(), std::numeric_limits<std::uint64_t>::max());
}

static_assert(!std::is_convertible_v<std::uint64_t, llme::OrderId>);
static_assert(!std::is_constructible_v<llme::OrderId>);

TEST(PriceTest, RefuseZeros) {
        auto result = llme::Price::create_price(0);
        EXPECT_FALSE(result.has_value());
}

TEST(PriceTest, RefuseNegative) {
        auto result = llme::Price::create_price(-1);
        EXPECT_FALSE(result.has_value());
}

TEST(PriceTest, CheckPriceGetMinTick)
{
    auto result = llme::Price::create_price(1);
    ASSERT_TRUE(result.has_value());
    EXPECT_EQ(result->get_price(), 1);
}

TEST(PriceTest, CheckPricePerserveTick)
{
    auto result = llme::Price::create_price(1025);
    ASSERT_TRUE(result.has_value());
    EXPECT_EQ(result->get_price(), 1025);
}