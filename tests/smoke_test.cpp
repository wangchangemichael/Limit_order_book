#include "llme/order_id.hpp"
#include "llme/price.hpp"
#include "llme/quantity.hpp"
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

TEST(PriceTest, CheckPriceGetMinTick) {
        auto result = llme::Price::create_price(1);
        ASSERT_TRUE(result.has_value());
        EXPECT_EQ(result->get_price(), 1);
}

TEST(PriceTest, CheckPricePerserveTick) {
        auto result = llme::Price::create_price(1025);
        ASSERT_TRUE(result.has_value());
        EXPECT_EQ(result->get_price(), 1025);
}

TEST(PriceTest, ComparePrice) {
        auto A = llme::Price::create_price(1000);
        auto B = llme::Price::create_price(1001);
        auto C = llme::Price::create_price(1000);
        ASSERT_TRUE(A.has_value());
        ASSERT_TRUE(B.has_value());
        ASSERT_TRUE(C.has_value());

        EXPECT_TRUE(*A != *B);
        EXPECT_TRUE(*A == *C);
        EXPECT_TRUE(*A < *B);
        EXPECT_TRUE(*B > *A);
        EXPECT_FALSE(*A < *C);
        EXPECT_FALSE(*A > *C);
}

TEST(PriceTest, CheckIllegalPriceMin) {
        auto Min = llme::Price::create_price(std::numeric_limits<std::int64_t>::min());
        ASSERT_FALSE(Min.has_value());
        auto Max = llme::Price::create_price(std::numeric_limits<std::int64_t>::max());
        ASSERT_TRUE(Max.has_value());
        EXPECT_EQ(Max->get_price(), std::numeric_limits<std::int64_t>::max());
}

static_assert(!std::is_convertible_v<std::int64_t, llme::Price>);
static_assert(!std::is_constructible_v<llme::Price>);

TEST(QuantityTest, CheckCreation) {
        llme::Quantity zero(0);
        llme::Quantity MillionPlusOne(1000001);

        EXPECT_EQ(zero.get_quantity(), 0);
        EXPECT_EQ(MillionPlusOne.get_quantity(), 1000001);
}

TEST(QuantityTest, CheckMaxValue) {
        llme::Quantity Max(std::numeric_limits<std::uint64_t>::max());
        EXPECT_EQ(Max.get_quantity(), std::numeric_limits<std::uint64_t>::max());
}

TEST(QuantityTest, CompareQuantity) {
        llme::Quantity A(0);
        llme::Quantity B(1);
        llme::Quantity C(0);

        EXPECT_TRUE(A != B);
        EXPECT_TRUE(A == C);
        EXPECT_TRUE(A < B);
        EXPECT_TRUE(B > A);
        EXPECT_FALSE(A < C);
        EXPECT_FALSE(A > C);
}

TEST(QuantityTest, CheckAdditionLegal) {
        llme::Quantity A(10);
        llme::Quantity B(5);

        bool res = A.try_add(B);
        EXPECT_TRUE(res);
        EXPECT_EQ(A.get_quantity(), 15);
        EXPECT_EQ(B.get_quantity(), 5);
}

TEST(QuantityTest, CheckAdditionIllegal) {
        llme::Quantity A(std::numeric_limits<std::uint64_t>::max());
        llme::Quantity B(1);

        bool res = A.try_add(B);
        EXPECT_EQ(res, false);
        EXPECT_EQ(A.get_quantity(), std::numeric_limits<std::uint64_t>::max());
}

TEST(QuantityTest, CheckBoundaries) {
        llme::Quantity A(std::numeric_limits<std::uint64_t>::max() - 273);
        llme::Quantity B(273);

        bool res = A.try_add(B);
        EXPECT_TRUE(res);
        EXPECT_EQ(A.get_quantity(), std::numeric_limits<std::uint64_t>::max());
        EXPECT_EQ(B.get_quantity(), 273);

        llme::Quantity C(std::numeric_limits<std::uint64_t>::max());
        llme::Quantity D(0);

        bool res2 = C.try_add(D);
        EXPECT_TRUE(res2);
        EXPECT_EQ(C.get_quantity(), std::numeric_limits<std::uint64_t>::max());
        EXPECT_EQ(D.get_quantity(), 0);
}

TEST(QuantityTest, CheckSubtractionLegal) {
        llme::Quantity A(10);
        llme::Quantity B(5);

        bool res = A.try_subtract(B);
        EXPECT_TRUE(res);
        EXPECT_EQ(A.get_quantity(), 5);
        EXPECT_EQ(B.get_quantity(), 5);
}

TEST(QuantityTest, CheckSubtractionBoundary) {
        llme::Quantity A(5);
        llme::Quantity B(5);

        bool res = A.try_subtract(B);
        EXPECT_TRUE(res);
        EXPECT_EQ(A.get_quantity(), 0);
        EXPECT_EQ(B.get_quantity(), 5);
}

TEST(QuantityTest, CheckSubtractionIllegal) {
        llme::Quantity A(5);
        llme::Quantity B(6);

        bool res = A.try_subtract(B);
        EXPECT_FALSE(res);
        EXPECT_EQ(A.get_quantity(), 5);
        EXPECT_EQ(B.get_quantity(), 6);
}

static_assert(!std::is_convertible_v<std::uint64_t, llme::Quantity>);
