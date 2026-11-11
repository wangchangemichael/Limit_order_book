#include "llme/order.hpp"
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

TEST(OrderTest, CheckOrderCreation) {
        std::optional<llme::OrderId> id = llme::OrderId::create_id(42);
        ASSERT_TRUE(id.has_value());
        llme::Quantity initial_quantity(100);
        std::optional<llme::Price> price = llme::Price::create_price(1025);
        ASSERT_TRUE(price.has_value());
        std::optional<llme::Order> res =
            llme::Order::create_order(*id, initial_quantity, *price, llme::Order::Direction::BUY);

        ASSERT_TRUE(res.has_value());

        EXPECT_EQ(res->query_id().id(), 42);
        EXPECT_EQ(res->query_total().get_quantity(), 100);
        EXPECT_EQ(res->query_left().get_quantity(), 100);
        EXPECT_EQ(res->query_price().get_price(), 1025);
        EXPECT_EQ(res->query_direction(), llme::Order::Direction::BUY);
}

TEST(OrderTest, Order0StockCreation) {
        std::optional<llme::OrderId> id = llme::OrderId::create_id(42);
        ASSERT_TRUE(id.has_value());
        llme::Quantity initial_quantity(0);
        std::optional<llme::Price> price = llme::Price::create_price(1025);
        ASSERT_TRUE(price.has_value());
        std::optional<llme::Order> res =
            llme::Order::create_order(*id, initial_quantity, *price, llme::Order::Direction::BUY);
        ASSERT_FALSE(res.has_value());
}

TEST(OrderTest, Order1StockCreation) {
        std::optional<llme::OrderId> id = llme::OrderId::create_id(42);
        ASSERT_TRUE(id.has_value());
        llme::Quantity initial_quantity(1);
        std::optional<llme::Price> price = llme::Price::create_price(1025);
        ASSERT_TRUE(price.has_value());
        std::optional<llme::Order> res =
            llme::Order::create_order(*id, initial_quantity, *price, llme::Order::Direction::BUY);
        ASSERT_TRUE(res.has_value());
        EXPECT_EQ(res->query_total().get_quantity(), 1);
        EXPECT_EQ(res->query_left().get_quantity(), 1);
}

TEST(OrderTest, Order1MStockCreation) {
        std::optional<llme::OrderId> id = llme::OrderId::create_id(42);
        ASSERT_TRUE(id.has_value());
        llme::Quantity initial_quantity(1000000);
        std::optional<llme::Price> price = llme::Price::create_price(1025);
        ASSERT_TRUE(price.has_value());
        std::optional<llme::Order> res =
            llme::Order::create_order(*id, initial_quantity, *price, llme::Order::Direction::BUY);
        ASSERT_TRUE(res.has_value());
        EXPECT_EQ(res->query_total().get_quantity(), 1000000);
        EXPECT_EQ(res->query_left().get_quantity(), 1000000);
}

TEST(OrderTest, Order1M1StockCreation) {
        std::optional<llme::OrderId> id = llme::OrderId::create_id(42);
        ASSERT_TRUE(id.has_value());
        llme::Quantity initial_quantity(1000001);
        std::optional<llme::Price> price = llme::Price::create_price(1025);
        ASSERT_TRUE(price.has_value());
        std::optional<llme::Order> res =
            llme::Order::create_order(*id, initial_quantity, *price, llme::Order::Direction::BUY);
        ASSERT_FALSE(res.has_value());
}

TEST(OrderTest, OrderPartialDeal) {
        std::optional<llme::OrderId> id = llme::OrderId::create_id(42);
        ASSERT_TRUE(id.has_value());
        std::optional<llme::Price> price = llme::Price::create_price(1025);
        ASSERT_TRUE(price.has_value());
        llme::Quantity initial_quantity(100);
        std::optional<llme::Order> order =
            llme::Order::create_order(*id, initial_quantity, *price, llme::Order::Direction::BUY);
        ASSERT_TRUE(order.has_value());

        llme::Quantity to_be_done(30);

        bool fill_succeeded = order->apply_fill(to_be_done);

        EXPECT_TRUE(fill_succeeded);
        EXPECT_EQ(order->query_id().id(), 42);
        EXPECT_EQ(order->query_total().get_quantity(), 100);
        EXPECT_EQ(order->query_left().get_quantity(), 70);
        EXPECT_EQ(order->query_price().get_price(), 1025);
        EXPECT_EQ(order->query_direction(), llme::Order::Direction::BUY);
}

TEST(OrderTest, OrderCompleteDeal) {
        std::optional<llme::OrderId> id = llme::OrderId::create_id(42);
        ASSERT_TRUE(id.has_value());
        std::optional<llme::Price> price = llme::Price::create_price(1025);
        ASSERT_TRUE(price.has_value());
        llme::Quantity initial_quantity(100);
        std::optional<llme::Order> order =
            llme::Order::create_order(*id, initial_quantity, *price, llme::Order::Direction::BUY);
        ASSERT_TRUE(order.has_value());

        llme::Quantity to_be_done_30(30);
        bool fill_succeeded_30 = order->apply_fill(to_be_done_30);
        ASSERT_TRUE(fill_succeeded_30);
        EXPECT_EQ(order->query_total().get_quantity(), 100);
        EXPECT_EQ(order->query_left().get_quantity(), 70);

        llme::Quantity to_be_done_70(70);
        bool fill_succeeded_70 = order->apply_fill(to_be_done_70);
        ASSERT_TRUE(fill_succeeded_70);
        EXPECT_EQ(order->query_total().get_quantity(), 100);
        EXPECT_EQ(order->query_left().get_quantity(), 0);

        llme::Quantity to_be_done_1(1);
        bool fill_succeeded_1 = order->apply_fill(to_be_done_1);
        EXPECT_FALSE(fill_succeeded_1);
        EXPECT_EQ(order->query_total().get_quantity(), 100);
        EXPECT_EQ(order->query_left().get_quantity(), 0);
}

TEST(OrderTest, RejectZeroFill) {
        std::optional<llme::OrderId> id = llme::OrderId::create_id(42);
        ASSERT_TRUE(id.has_value());
        std::optional<llme::Price> price = llme::Price::create_price(1025);
        ASSERT_TRUE(price.has_value());
        llme::Quantity initial_quantity(100);
        std::optional<llme::Order> order =
            llme::Order::create_order(*id, initial_quantity, *price, llme::Order::Direction::BUY);
        ASSERT_TRUE(order.has_value());

        llme::Quantity to_be_done_0(0);
        bool fill_succeeded_0 = order->apply_fill(to_be_done_0);
        EXPECT_FALSE(fill_succeeded_0);
        EXPECT_EQ(order->query_total().get_quantity(), 100);
        EXPECT_EQ(order->query_left().get_quantity(), 100);

        EXPECT_EQ(order->query_id().id(), 42);
        EXPECT_EQ(order->query_price().get_price(), 1025);
        EXPECT_EQ(order->query_direction(), llme::Order::Direction::BUY);
}

TEST(OrderTest, RejectFillExceedingRemaining) {
        std::optional<llme::OrderId> id = llme::OrderId::create_id(42);
        ASSERT_TRUE(id.has_value());
        std::optional<llme::Price> price = llme::Price::create_price(1025);
        ASSERT_TRUE(price.has_value());
        llme::Quantity initial_quantity(100);
        std::optional<llme::Order> order =
            llme::Order::create_order(*id, initial_quantity, *price, llme::Order::Direction::BUY);
        ASSERT_TRUE(order.has_value());
        llme::Quantity to_be_done_30(30);
        bool fill_succeeded_30 = order->apply_fill(to_be_done_30);
        ASSERT_TRUE(fill_succeeded_30);
        EXPECT_EQ(order->query_total().get_quantity(), 100);
        EXPECT_EQ(order->query_left().get_quantity(), 70);

        EXPECT_EQ(order->query_id().id(), 42);
        EXPECT_EQ(order->query_price().get_price(), 1025);
        EXPECT_EQ(order->query_direction(), llme::Order::Direction::BUY);

        llme::Quantity to_be_done_71(71);
        bool fill_succeeded_71 = order->apply_fill(to_be_done_71);
        EXPECT_FALSE(fill_succeeded_71);
        EXPECT_EQ(order->query_total().get_quantity(), 100);
        EXPECT_EQ(order->query_left().get_quantity(), 70);

        EXPECT_EQ(order->query_id().id(), 42);
        EXPECT_EQ(order->query_price().get_price(), 1025);
        EXPECT_EQ(order->query_direction(), llme::Order::Direction::BUY);
}