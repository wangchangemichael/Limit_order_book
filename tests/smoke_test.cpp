#include "llme/command_processing.hpp"
#include "llme/order.hpp"
#include "llme/order_command.hpp"
#include "llme/order_id.hpp"
#include "llme/price.hpp"
#include "llme/price_level.hpp"
#include "llme/quantity.hpp"
#include <gtest/gtest.h>
#include <limits>
#include <type_traits>
#include <variant>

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

TEST(PriceLevelTest, EmptyLevelTest) {
        auto p = llme::Price::create_price(1025);
        ASSERT_TRUE(p.has_value());
        llme::PriceLevel pl{*p, llme::Order::Direction::BUY};

        EXPECT_TRUE(pl.is_empty());
        EXPECT_EQ(pl.query_price().get_price(), 1025);
        EXPECT_EQ(pl.query_left().get_quantity(), 0);
        EXPECT_EQ(pl.query_order_number(), 0);
        EXPECT_EQ(pl.query_direction(), llme::Order::Direction::BUY);
}

TEST(PriceLevelTest, InsertOneOrder) {
        auto p = llme::Price::create_price(1025);
        ASSERT_TRUE(p.has_value());
        llme::PriceLevel pl{*p, llme::Order::Direction::BUY};

        std::optional<llme::OrderId> id = llme::OrderId::create_id(42);
        ASSERT_TRUE(id.has_value());
        std::optional<llme::Price> price = llme::Price::create_price(1025);
        ASSERT_TRUE(price.has_value());
        llme::Quantity initial_quantity(100);
        std::optional<llme::Order> order =
            llme::Order::create_order(*id, initial_quantity, *price, llme::Order::Direction::BUY);
        ASSERT_TRUE(order.has_value());

        bool res = pl.insert(*order);
        ASSERT_TRUE(res);
        EXPECT_FALSE(pl.is_empty());
        EXPECT_EQ(pl.query_left().get_quantity(), 100);
        EXPECT_EQ(pl.query_order_number(), 1);
        EXPECT_EQ(pl.query_price().get_price(), 1025);
        EXPECT_EQ(pl.query_direction(), llme::Order::Direction::BUY);
}

TEST(PriceLevelTest, InsertFailWithDupilcatedID) {
        auto p = llme::Price::create_price(1025);
        ASSERT_TRUE(p.has_value());
        llme::PriceLevel pl{*p, llme::Order::Direction::BUY};

        std::optional<llme::OrderId> id = llme::OrderId::create_id(42);
        ASSERT_TRUE(id.has_value());
        std::optional<llme::Price> price = llme::Price::create_price(1025);
        ASSERT_TRUE(price.has_value());
        llme::Quantity initial_quantity(100);
        std::optional<llme::Order> order =
            llme::Order::create_order(*id, initial_quantity, *price, llme::Order::Direction::BUY);
        ASSERT_TRUE(order.has_value());

        llme::Quantity initial_quantity_1(50);
        std::optional<llme::Order> order_1 =
            llme::Order::create_order(*id, initial_quantity_1, *price, llme::Order::Direction::BUY);
        ASSERT_TRUE(order_1.has_value());

        bool should_be_good = pl.insert(*order);
        ASSERT_TRUE(should_be_good);
        bool should_be_bad = pl.insert(*order_1);
        ASSERT_FALSE(should_be_bad);

        EXPECT_FALSE(pl.is_empty());
        EXPECT_EQ(pl.query_left().get_quantity(), 100);
        EXPECT_EQ(pl.query_order_number(), 1);
        EXPECT_EQ(pl.query_price().get_price(), 1025);
        EXPECT_EQ(pl.query_direction(), llme::Order::Direction::BUY);
}

TEST(PriceLevelTest, InsertFailWithUnmatchedPrice) {
        auto p = llme::Price::create_price(1025);
        ASSERT_TRUE(p.has_value());
        llme::PriceLevel pl{*p, llme::Order::Direction::BUY};

        std::optional<llme::OrderId> id = llme::OrderId::create_id(42);
        ASSERT_TRUE(id.has_value());
        std::optional<llme::Price> price = llme::Price::create_price(1000);
        ASSERT_TRUE(price.has_value());
        llme::Quantity initial_quantity(100);
        std::optional<llme::Order> order =
            llme::Order::create_order(*id, initial_quantity, *price, llme::Order::Direction::BUY);
        ASSERT_TRUE(order.has_value());

        bool should_be_bad = pl.insert(*order);

        ASSERT_FALSE(should_be_bad);

        EXPECT_TRUE(pl.is_empty());
        EXPECT_EQ(pl.query_left().get_quantity(), 0);
        EXPECT_EQ(pl.query_order_number(), 0);
        EXPECT_EQ(pl.query_price().get_price(), 1025);
        EXPECT_EQ(pl.query_direction(), llme::Order::Direction::BUY);
}

TEST(PriceLevelTest, InsertFailWithUnmatchedDirection) {
        auto p = llme::Price::create_price(1025);
        ASSERT_TRUE(p.has_value());
        llme::PriceLevel pl{*p, llme::Order::Direction::BUY};

        std::optional<llme::OrderId> id = llme::OrderId::create_id(42);
        ASSERT_TRUE(id.has_value());
        std::optional<llme::Price> price = llme::Price::create_price(1025);
        ASSERT_TRUE(price.has_value());
        llme::Quantity initial_quantity(100);
        std::optional<llme::Order> order =
            llme::Order::create_order(*id, initial_quantity, *price, llme::Order::Direction::SELL);
        ASSERT_TRUE(order.has_value());

        bool should_be_bad = pl.insert(*order);

        ASSERT_FALSE(should_be_bad);

        EXPECT_TRUE(pl.is_empty());
        EXPECT_EQ(pl.query_left().get_quantity(), 0);
        EXPECT_EQ(pl.query_order_number(), 0);
        EXPECT_EQ(pl.query_price().get_price(), 1025);
        EXPECT_EQ(pl.query_direction(), llme::Order::Direction::BUY);
}

TEST(PriceLevelTest, InsertFailWithZeroLeft) {
        auto p = llme::Price::create_price(1025);
        ASSERT_TRUE(p.has_value());
        llme::PriceLevel pl{*p, llme::Order::Direction::BUY};

        std::optional<llme::OrderId> id = llme::OrderId::create_id(42);
        ASSERT_TRUE(id.has_value());
        std::optional<llme::Price> price = llme::Price::create_price(1025);
        ASSERT_TRUE(price.has_value());
        llme::Quantity initial_quantity(10);
        std::optional<llme::Order> order =
            llme::Order::create_order(*id, initial_quantity, *price, llme::Order::Direction::BUY);
        ASSERT_TRUE(order.has_value());

        bool fill_succeeded = order->apply_fill(llme::Quantity(10));
        ASSERT_TRUE(fill_succeeded);
        ASSERT_EQ(order->query_left().get_quantity(), 0);
        bool should_be_bad = pl.insert(*order);

        ASSERT_FALSE(should_be_bad);

        EXPECT_TRUE(pl.is_empty());
        EXPECT_EQ(pl.query_left().get_quantity(), 0);
        EXPECT_EQ(pl.query_order_number(), 0);
        EXPECT_EQ(pl.query_price().get_price(), 1025);
        EXPECT_EQ(pl.query_direction(), llme::Order::Direction::BUY);
}

TEST(PriceLevelTest, CheckFrontIdWithEmptyQueue) {
        auto p = llme::Price::create_price(1025);
        ASSERT_TRUE(p.has_value());
        llme::PriceLevel pl{*p, llme::Order::Direction::BUY};
        std::optional<llme::OrderId> res = pl.front_id();
        ASSERT_FALSE(res.has_value());
}

TEST(PriceLevelTest, InsertMultipleRound) {
        auto p = llme::Price::create_price(1025);
        ASSERT_TRUE(p.has_value());
        llme::PriceLevel pl{*p, llme::Order::Direction::BUY};

        std::optional<llme::OrderId> id = llme::OrderId::create_id(90);
        ASSERT_TRUE(id.has_value());
        std::optional<llme::Price> price = llme::Price::create_price(1025);
        ASSERT_TRUE(price.has_value());
        llme::Quantity initial_quantity(100);
        std::optional<llme::Order> order =
            llme::Order::create_order(*id, initial_quantity, *price, llme::Order::Direction::BUY);
        ASSERT_TRUE(order.has_value());

        std::optional<llme::OrderId> id_1 = llme::OrderId::create_id(10);
        ASSERT_TRUE(id_1.has_value());
        llme::Quantity initial_quantity_1(50);
        std::optional<llme::Order> order_1 = llme::Order::create_order(
            *id_1, initial_quantity_1, *price, llme::Order::Direction::BUY);
        ASSERT_TRUE(order_1.has_value());

        bool should_be_good = pl.insert(*order);
        ASSERT_TRUE(should_be_good);
        bool should_be_good_1 = pl.insert(*order_1);
        ASSERT_TRUE(should_be_good_1);

        EXPECT_FALSE(pl.is_empty());
        EXPECT_EQ(pl.query_left().get_quantity(), 150);
        EXPECT_EQ(pl.query_order_number(), 2);
        EXPECT_EQ(pl.query_price().get_price(), 1025);
        EXPECT_EQ(pl.query_direction(), llme::Order::Direction::BUY);
        auto res = pl.front_id();
        ASSERT_TRUE(res.has_value());
        EXPECT_EQ(res->id(), 90);
}

TEST(PriceLevelTest, InsertPartiallyFilledOrder) {
        auto price = llme::Price::create_price(1025);
        ASSERT_TRUE(price.has_value());

        auto id = llme::OrderId::create_id(42);
        ASSERT_TRUE(id.has_value());

        llme::PriceLevel level{*price, llme::Order::Direction::BUY};

        auto order = llme::Order::create_order(*id, llme::Quantity{100}, *price,
                                               llme::Order::Direction::BUY);
        ASSERT_TRUE(order.has_value());

        ASSERT_TRUE(order->apply_fill(llme::Quantity{30}));
        ASSERT_EQ(order->query_left().get_quantity(), 70);

        ASSERT_TRUE(level.insert(*order));

        EXPECT_FALSE(level.is_empty());
        EXPECT_EQ(level.query_order_number(), 1);
        EXPECT_EQ(level.query_left().get_quantity(), 70);
        EXPECT_EQ(level.query_price().get_price(), 1025);
        EXPECT_EQ(level.query_direction(), llme::Order::Direction::BUY);
}

TEST(PriceLevelTest, RejectMultipleSameId) {
        auto p = llme::Price::create_price(1025);
        ASSERT_TRUE(p.has_value());
        llme::PriceLevel pl{*p, llme::Order::Direction::BUY};

        std::optional<llme::OrderId> id = llme::OrderId::create_id(90);
        ASSERT_TRUE(id.has_value());
        std::optional<llme::Price> price = llme::Price::create_price(1025);
        ASSERT_TRUE(price.has_value());
        llme::Quantity initial_quantity(100);
        std::optional<llme::Order> order =
            llme::Order::create_order(*id, initial_quantity, *price, llme::Order::Direction::BUY);
        ASSERT_TRUE(order.has_value());

        std::optional<llme::OrderId> id_1 = llme::OrderId::create_id(10);
        ASSERT_TRUE(id_1.has_value());
        llme::Quantity initial_quantity_1(50);
        std::optional<llme::Order> order_1 = llme::Order::create_order(
            *id_1, initial_quantity_1, *price, llme::Order::Direction::BUY);
        ASSERT_TRUE(order_1.has_value());

        bool should_be_good = pl.insert(*order);
        ASSERT_TRUE(should_be_good);
        bool should_be_good_1 = pl.insert(*order_1);
        ASSERT_TRUE(should_be_good_1);

        EXPECT_FALSE(pl.is_empty());
        EXPECT_EQ(pl.query_left().get_quantity(), 150);
        EXPECT_EQ(pl.query_order_number(), 2);
        EXPECT_EQ(pl.query_price().get_price(), 1025);
        EXPECT_EQ(pl.query_direction(), llme::Order::Direction::BUY);
        auto res = pl.front_id();
        ASSERT_TRUE(res.has_value());
        EXPECT_EQ(res->id(), 90);

        bool should_be_bad = pl.insert(*order_1);
        EXPECT_FALSE(should_be_bad);
        EXPECT_FALSE(pl.is_empty());
        EXPECT_EQ(pl.query_left().get_quantity(), 150);
        EXPECT_EQ(pl.query_order_number(), 2);
        EXPECT_EQ(pl.query_price().get_price(), 1025);
        EXPECT_EQ(pl.query_direction(), llme::Order::Direction::BUY);
        auto res_2 = pl.front_id();
        ASSERT_TRUE(res_2.has_value());
        EXPECT_EQ(res_2->id(), 90);
}

TEST(PriceLevelTest, RejectCancelFromEmptyLevel) {
        auto p = llme::Price::create_price(1025);
        ASSERT_TRUE(p.has_value());
        llme::PriceLevel pl{*p, llme::Order::Direction::BUY};

        std::optional<llme::OrderId> testId = llme::OrderId::create_id(3);
        ASSERT_TRUE(testId.has_value());

        auto cancel_result = pl.cancel(*testId);

        EXPECT_FALSE(cancel_result.has_value());

        auto front_id = pl.front_id();
        ASSERT_FALSE(front_id.has_value());

        EXPECT_TRUE(pl.is_empty());
        EXPECT_EQ(pl.query_left().get_quantity(), 0);
        EXPECT_EQ(pl.query_order_number(), 0);
        EXPECT_EQ(pl.query_price().get_price(), 1025);
        EXPECT_EQ(pl.query_direction(), llme::Order::Direction::BUY);
}

TEST(PriceLevelTest, RejectCancelWithInvalidId) {
        auto p = llme::Price::create_price(1025);
        ASSERT_TRUE(p.has_value());
        llme::PriceLevel pl{*p, llme::Order::Direction::BUY};

        std::optional<llme::OrderId> id = llme::OrderId::create_id(90);
        ASSERT_TRUE(id.has_value());
        std::optional<llme::Price> price = llme::Price::create_price(1025);
        ASSERT_TRUE(price.has_value());
        llme::Quantity initial_quantity(100);
        std::optional<llme::Order> order =
            llme::Order::create_order(*id, initial_quantity, *price, llme::Order::Direction::BUY);
        ASSERT_TRUE(order.has_value());

        bool insert_succeeded = pl.insert(*order);
        ASSERT_TRUE(insert_succeeded);
        EXPECT_FALSE(pl.is_empty());
        EXPECT_EQ(pl.query_left().get_quantity(), 100);
        EXPECT_EQ(pl.query_order_number(), 1);
        EXPECT_EQ(pl.query_price().get_price(), 1025);
        EXPECT_EQ(pl.query_direction(), llme::Order::Direction::BUY);

        std::optional<llme::OrderId> testId = llme::OrderId::create_id(30);
        ASSERT_TRUE(testId.has_value());
        auto cancel_succeeded = pl.cancel(*testId);

        EXPECT_FALSE(cancel_succeeded.has_value());

        auto front_id = pl.front_id();
        ASSERT_TRUE(front_id.has_value());
        EXPECT_EQ(*front_id, *id);

        EXPECT_FALSE(pl.is_empty());
        EXPECT_EQ(pl.query_left().get_quantity(), 100);
        EXPECT_EQ(pl.query_order_number(), 1);
        EXPECT_EQ(pl.query_price().get_price(), 1025);
        EXPECT_EQ(pl.query_direction(), llme::Order::Direction::BUY);
}

TEST(PriceLevelTest, CancelTheOnlyOrder) {
        auto p = llme::Price::create_price(1025);
        ASSERT_TRUE(p.has_value());
        llme::PriceLevel pl{*p, llme::Order::Direction::BUY};

        std::optional<llme::OrderId> id = llme::OrderId::create_id(90);
        ASSERT_TRUE(id.has_value());
        std::optional<llme::Price> price = llme::Price::create_price(1025);
        ASSERT_TRUE(price.has_value());
        llme::Quantity initial_quantity(100);
        std::optional<llme::Order> order =
            llme::Order::create_order(*id, initial_quantity, *price, llme::Order::Direction::BUY);
        ASSERT_TRUE(order.has_value());

        bool insert_succeeded = pl.insert(*order);
        ASSERT_TRUE(insert_succeeded);

        auto cancel_succeeded = pl.cancel(*id);
        ASSERT_TRUE(cancel_succeeded.has_value());
        EXPECT_EQ(cancel_succeeded->get_quantity(), 100);

        auto front_id = pl.front_id();
        ASSERT_FALSE(front_id.has_value());

        EXPECT_TRUE(pl.is_empty());
        EXPECT_EQ(pl.query_left().get_quantity(), 0);
        EXPECT_EQ(pl.query_order_number(), 0);
        EXPECT_EQ(pl.query_price().get_price(), 1025);
        EXPECT_EQ(pl.query_direction(), llme::Order::Direction::BUY);
}

TEST(PriceLevelTest, CancelQueueFront) {
        auto p = llme::Price::create_price(1025);
        ASSERT_TRUE(p.has_value());
        llme::PriceLevel pl{*p, llme::Order::Direction::BUY};

        std::optional<llme::OrderId> id = llme::OrderId::create_id(90);
        ASSERT_TRUE(id.has_value());
        std::optional<llme::Price> price = llme::Price::create_price(1025);
        ASSERT_TRUE(price.has_value());
        llme::Quantity initial_quantity(100);
        std::optional<llme::Order> order =
            llme::Order::create_order(*id, initial_quantity, *price, llme::Order::Direction::BUY);
        ASSERT_TRUE(order.has_value());

        std::optional<llme::OrderId> id_1 = llme::OrderId::create_id(10);
        ASSERT_TRUE(id_1.has_value());
        llme::Quantity initial_quantity_1(50);
        std::optional<llme::Order> order_1 = llme::Order::create_order(
            *id_1, initial_quantity_1, *price, llme::Order::Direction::BUY);
        ASSERT_TRUE(order_1.has_value());

        bool should_be_good = pl.insert(*order);
        ASSERT_TRUE(should_be_good);
        bool should_be_good_1 = pl.insert(*order_1);
        ASSERT_TRUE(should_be_good_1);

        EXPECT_FALSE(pl.is_empty());
        EXPECT_EQ(pl.query_left().get_quantity(), 150);
        EXPECT_EQ(pl.query_order_number(), 2);
        EXPECT_EQ(pl.query_price().get_price(), 1025);
        EXPECT_EQ(pl.query_direction(), llme::Order::Direction::BUY);
        auto res = pl.front_id();
        ASSERT_TRUE(res.has_value());
        EXPECT_EQ(res->id(), 90);

        auto cancel_succeeded = pl.cancel(*res);
        ASSERT_TRUE(cancel_succeeded.has_value());
        EXPECT_EQ(cancel_succeeded->get_quantity(), 100);

        std::optional<llme::OrderId> front_id = pl.front_id();
        ASSERT_TRUE(front_id.has_value());
        EXPECT_EQ(*front_id, *id_1);

        EXPECT_FALSE(pl.is_empty());
        EXPECT_EQ(pl.query_left().get_quantity(), 50);
        EXPECT_EQ(pl.query_order_number(), 1);
        EXPECT_EQ(pl.query_price().get_price(), 1025);
        EXPECT_EQ(pl.query_direction(), llme::Order::Direction::BUY);
}

TEST(PriceLevelTest, CancelQueueMiddle) {
        auto p = llme::Price::create_price(1025);
        ASSERT_TRUE(p.has_value());
        llme::PriceLevel pl{*p, llme::Order::Direction::BUY};

        std::optional<llme::OrderId> id = llme::OrderId::create_id(90);
        ASSERT_TRUE(id.has_value());
        std::optional<llme::Price> price = llme::Price::create_price(1025);
        ASSERT_TRUE(price.has_value());
        llme::Quantity initial_quantity(100);
        std::optional<llme::Order> order =
            llme::Order::create_order(*id, initial_quantity, *price, llme::Order::Direction::BUY);
        ASSERT_TRUE(order.has_value());

        std::optional<llme::OrderId> id_1 = llme::OrderId::create_id(10);
        ASSERT_TRUE(id_1.has_value());
        llme::Quantity initial_quantity_1(50);
        std::optional<llme::Order> order_1 = llme::Order::create_order(
            *id_1, initial_quantity_1, *price, llme::Order::Direction::BUY);
        ASSERT_TRUE(order_1.has_value());

        std::optional<llme::OrderId> id_2 = llme::OrderId::create_id(40);
        ASSERT_TRUE(id_2.has_value());
        llme::Quantity initial_quantity_2(30);
        std::optional<llme::Order> order_2 = llme::Order::create_order(
            *id_2, initial_quantity_2, *price, llme::Order::Direction::BUY);
        ASSERT_TRUE(order_2.has_value());

        bool should_be_good = pl.insert(*order);
        ASSERT_TRUE(should_be_good);
        bool should_be_good_1 = pl.insert(*order_1);
        ASSERT_TRUE(should_be_good_1);
        bool should_be_good_2 = pl.insert(*order_2);
        ASSERT_TRUE(should_be_good_2);

        EXPECT_FALSE(pl.is_empty());
        EXPECT_EQ(pl.query_left().get_quantity(), 180);
        EXPECT_EQ(pl.query_order_number(), 3);
        EXPECT_EQ(pl.query_price().get_price(), 1025);
        EXPECT_EQ(pl.query_direction(), llme::Order::Direction::BUY);

        auto cancel_succeeded = pl.cancel(*id_1);
        ASSERT_TRUE(cancel_succeeded.has_value());
        EXPECT_EQ(cancel_succeeded->get_quantity(), 50);

        auto front_id = pl.front_id();
        ASSERT_TRUE(front_id.has_value());
        EXPECT_EQ(*front_id, *id);

        EXPECT_FALSE(pl.is_empty());
        EXPECT_EQ(pl.query_left().get_quantity(), 130);
        EXPECT_EQ(pl.query_order_number(), 2);
        EXPECT_EQ(pl.query_price().get_price(), 1025);
        EXPECT_EQ(pl.query_direction(), llme::Order::Direction::BUY);

        cancel_succeeded = pl.cancel(*id);
        ASSERT_TRUE(cancel_succeeded.has_value());
        EXPECT_EQ(cancel_succeeded->get_quantity(), 100);

        front_id = pl.front_id();
        ASSERT_TRUE(front_id.has_value());
        EXPECT_EQ(*front_id, *id_2);

        EXPECT_FALSE(pl.is_empty());
        EXPECT_EQ(pl.query_left().get_quantity(), 30);
        EXPECT_EQ(pl.query_order_number(), 1);
        EXPECT_EQ(pl.query_price().get_price(), 1025);
        EXPECT_EQ(pl.query_direction(), llme::Order::Direction::BUY);
}

TEST(PriceLevelTest, CancelQueueTail) {
        auto p = llme::Price::create_price(1025);
        ASSERT_TRUE(p.has_value());
        llme::PriceLevel pl{*p, llme::Order::Direction::BUY};

        std::optional<llme::OrderId> id = llme::OrderId::create_id(90);
        ASSERT_TRUE(id.has_value());
        std::optional<llme::Price> price = llme::Price::create_price(1025);
        ASSERT_TRUE(price.has_value());
        llme::Quantity initial_quantity(100);
        std::optional<llme::Order> order =
            llme::Order::create_order(*id, initial_quantity, *price, llme::Order::Direction::BUY);
        ASSERT_TRUE(order.has_value());

        std::optional<llme::OrderId> id_1 = llme::OrderId::create_id(10);
        ASSERT_TRUE(id_1.has_value());
        llme::Quantity initial_quantity_1(50);
        std::optional<llme::Order> order_1 = llme::Order::create_order(
            *id_1, initial_quantity_1, *price, llme::Order::Direction::BUY);
        ASSERT_TRUE(order_1.has_value());

        std::optional<llme::OrderId> id_2 = llme::OrderId::create_id(40);
        ASSERT_TRUE(id_2.has_value());
        llme::Quantity initial_quantity_2(30);
        std::optional<llme::Order> order_2 = llme::Order::create_order(
            *id_2, initial_quantity_2, *price, llme::Order::Direction::BUY);
        ASSERT_TRUE(order_2.has_value());

        bool should_be_good = pl.insert(*order);
        ASSERT_TRUE(should_be_good);
        bool should_be_good_1 = pl.insert(*order_1);
        ASSERT_TRUE(should_be_good_1);
        bool should_be_good_2 = pl.insert(*order_2);
        ASSERT_TRUE(should_be_good_2);

        EXPECT_FALSE(pl.is_empty());
        EXPECT_EQ(pl.query_left().get_quantity(), 180);
        EXPECT_EQ(pl.query_order_number(), 3);
        EXPECT_EQ(pl.query_price().get_price(), 1025);
        EXPECT_EQ(pl.query_direction(), llme::Order::Direction::BUY);

        auto cancel_succeeded = pl.cancel(*id_2);
        ASSERT_TRUE(cancel_succeeded.has_value());
        EXPECT_EQ(cancel_succeeded->get_quantity(), 30);

        auto front_id = pl.front_id();
        ASSERT_TRUE(front_id.has_value());
        EXPECT_EQ(*front_id, *id);

        EXPECT_FALSE(pl.is_empty());
        EXPECT_EQ(pl.query_left().get_quantity(), 150);
        EXPECT_EQ(pl.query_order_number(), 2);
        EXPECT_EQ(pl.query_price().get_price(), 1025);
        EXPECT_EQ(pl.query_direction(), llme::Order::Direction::BUY);

        cancel_succeeded = pl.cancel(*id);
        ASSERT_TRUE(cancel_succeeded.has_value());
        EXPECT_EQ(cancel_succeeded->get_quantity(), 100);

        front_id = pl.front_id();
        ASSERT_TRUE(front_id.has_value());
        EXPECT_EQ(*front_id, *id_1);

        EXPECT_FALSE(pl.is_empty());
        EXPECT_EQ(pl.query_left().get_quantity(), 50);
        EXPECT_EQ(pl.query_order_number(), 1);
        EXPECT_EQ(pl.query_price().get_price(), 1025);
        EXPECT_EQ(pl.query_direction(), llme::Order::Direction::BUY);
}

TEST(PriceLevelTest, CancelHalfFilledOrder) {
        auto p = llme::Price::create_price(1025);
        ASSERT_TRUE(p.has_value());
        llme::PriceLevel pl{*p, llme::Order::Direction::BUY};

        std::optional<llme::OrderId> id = llme::OrderId::create_id(90);
        ASSERT_TRUE(id.has_value());
        std::optional<llme::Price> price = llme::Price::create_price(1025);
        ASSERT_TRUE(price.has_value());
        llme::Quantity initial_quantity(100);
        std::optional<llme::Order> order =
            llme::Order::create_order(*id, initial_quantity, *price, llme::Order::Direction::BUY);
        ASSERT_TRUE(order.has_value());

        std::optional<llme::OrderId> id_1 = llme::OrderId::create_id(10);
        ASSERT_TRUE(id_1.has_value());
        llme::Quantity initial_quantity_1(50);
        std::optional<llme::Order> order_1 = llme::Order::create_order(
            *id_1, initial_quantity_1, *price, llme::Order::Direction::BUY);
        ASSERT_TRUE(order_1.has_value());

        bool fill_success = order_1->apply_fill(llme::Quantity(30));
        ASSERT_TRUE(fill_success);

        bool should_be_good = pl.insert(*order);
        ASSERT_TRUE(should_be_good);
        bool should_be_good_1 = pl.insert(*order_1);
        ASSERT_TRUE(should_be_good_1);

        EXPECT_FALSE(pl.is_empty());
        EXPECT_EQ(pl.query_left().get_quantity(), 120);
        EXPECT_EQ(pl.query_order_number(), 2);
        EXPECT_EQ(pl.query_price().get_price(), 1025);
        EXPECT_EQ(pl.query_direction(), llme::Order::Direction::BUY);

        auto cancel_succeeded = pl.cancel(*id_1);
        ASSERT_TRUE(cancel_succeeded.has_value());
        EXPECT_EQ(cancel_succeeded->get_quantity(), 20);

        auto front_id = pl.front_id();
        ASSERT_TRUE(front_id.has_value());
        EXPECT_EQ(*front_id, *id);

        EXPECT_FALSE(pl.is_empty());
        EXPECT_EQ(pl.query_left().get_quantity(), 100);
        EXPECT_EQ(pl.query_order_number(), 1);
        EXPECT_EQ(pl.query_price().get_price(), 1025);
        EXPECT_EQ(pl.query_direction(), llme::Order::Direction::BUY);
}

TEST(PriceLevelTest, RejectDuplicatedCancel) {
        auto p = llme::Price::create_price(1025);
        ASSERT_TRUE(p.has_value());
        llme::PriceLevel pl{*p, llme::Order::Direction::BUY};

        std::optional<llme::OrderId> id = llme::OrderId::create_id(90);
        ASSERT_TRUE(id.has_value());
        std::optional<llme::Price> price = llme::Price::create_price(1025);
        ASSERT_TRUE(price.has_value());
        llme::Quantity initial_quantity(100);
        std::optional<llme::Order> order =
            llme::Order::create_order(*id, initial_quantity, *price, llme::Order::Direction::BUY);
        ASSERT_TRUE(order.has_value());

        std::optional<llme::OrderId> id_1 = llme::OrderId::create_id(10);
        ASSERT_TRUE(id_1.has_value());
        llme::Quantity initial_quantity_1(50);
        std::optional<llme::Order> order_1 = llme::Order::create_order(
            *id_1, initial_quantity_1, *price, llme::Order::Direction::BUY);
        ASSERT_TRUE(order_1.has_value());

        bool fill_success = order_1->apply_fill(llme::Quantity(30));
        ASSERT_TRUE(fill_success);

        bool should_be_good = pl.insert(*order);
        ASSERT_TRUE(should_be_good);
        bool should_be_good_1 = pl.insert(*order_1);
        ASSERT_TRUE(should_be_good_1);

        EXPECT_FALSE(pl.is_empty());
        EXPECT_EQ(pl.query_left().get_quantity(), 120);
        EXPECT_EQ(pl.query_order_number(), 2);
        EXPECT_EQ(pl.query_price().get_price(), 1025);
        EXPECT_EQ(pl.query_direction(), llme::Order::Direction::BUY);

        auto cancel_succeeded = pl.cancel(*id_1);
        ASSERT_TRUE(cancel_succeeded.has_value());
        EXPECT_EQ(cancel_succeeded->get_quantity(), 20);

        auto front_id = pl.front_id();
        ASSERT_TRUE(front_id.has_value());
        EXPECT_EQ(*front_id, *id);

        EXPECT_FALSE(pl.is_empty());
        EXPECT_EQ(pl.query_left().get_quantity(), 100);
        EXPECT_EQ(pl.query_order_number(), 1);
        EXPECT_EQ(pl.query_price().get_price(), 1025);
        EXPECT_EQ(pl.query_direction(), llme::Order::Direction::BUY);

        auto cancel_succeeded_1 = pl.cancel(*id_1);
        ASSERT_FALSE(cancel_succeeded_1.has_value());

        front_id = pl.front_id();
        ASSERT_TRUE(front_id.has_value());
        EXPECT_EQ(*front_id, *id);

        EXPECT_FALSE(pl.is_empty());
        EXPECT_EQ(pl.query_left().get_quantity(), 100);
        EXPECT_EQ(pl.query_order_number(), 1);
        EXPECT_EQ(pl.query_price().get_price(), 1025);
        EXPECT_EQ(pl.query_direction(), llme::Order::Direction::BUY);
}

TEST(PriceLevelTest, RejectFillOnEmptyLevel) {
        auto price = llme::Price::create_price(1025);
        ASSERT_TRUE(price.has_value());

        llme::PriceLevel level{*price, llme::Order::Direction::BUY};

        EXPECT_FALSE(level.apply_front_fill(llme::Quantity{1}));

        EXPECT_TRUE(level.is_empty());
        EXPECT_EQ(level.query_order_number(), 0);
        EXPECT_EQ(level.query_left().get_quantity(), 0);
        EXPECT_FALSE(level.front_id().has_value());
        EXPECT_EQ(level.query_price().get_price(), 1025);
        EXPECT_EQ(level.query_direction(), llme::Order::Direction::BUY);
}

TEST(PriceLevelTest, RejectFillWith0Quantity) {
        auto price = llme::Price::create_price(1025);
        ASSERT_TRUE(price.has_value());

        llme::PriceLevel pl{*price, llme::Order::Direction::BUY};

        std::optional<llme::OrderId> id = llme::OrderId::create_id(90);
        ASSERT_TRUE(id.has_value());
        llme::Quantity initial_quantity(100);
        std::optional<llme::Order> order =
            llme::Order::create_order(*id, initial_quantity, *price, llme::Order::Direction::BUY);
        ASSERT_TRUE(order.has_value());

        bool insert_success = pl.insert(*order);
        ASSERT_TRUE(insert_success);

        bool front_fill_success = pl.apply_front_fill(llme::Quantity(0));

        EXPECT_FALSE(front_fill_success);
        auto front_id = pl.front_id();
        ASSERT_TRUE(front_id.has_value());
        EXPECT_EQ(*front_id, *id);

        EXPECT_FALSE(pl.is_empty());
        EXPECT_EQ(pl.query_left().get_quantity(), 100);
        EXPECT_EQ(pl.query_order_number(), 1);
        EXPECT_EQ(pl.query_price().get_price(), 1025);
        EXPECT_EQ(pl.query_direction(), llme::Order::Direction::BUY);
}

TEST(PriceLevelTest, PartiallyFillFrontOrder) {
        auto price = llme::Price::create_price(1025);
        ASSERT_TRUE(price.has_value());

        auto id_a = llme::OrderId::create_id(90);
        auto id_b = llme::OrderId::create_id(10);
        ASSERT_TRUE(id_a.has_value());
        ASSERT_TRUE(id_b.has_value());

        auto order_a = llme::Order::create_order(*id_a, llme::Quantity{100}, *price,
                                                 llme::Order::Direction::BUY);
        auto order_b = llme::Order::create_order(*id_b, llme::Quantity{50}, *price,
                                                 llme::Order::Direction::BUY);
        ASSERT_TRUE(order_a.has_value());
        ASSERT_TRUE(order_b.has_value());

        llme::PriceLevel level{*price, llme::Order::Direction::BUY};
        ASSERT_TRUE(level.insert(*order_a));
        ASSERT_TRUE(level.insert(*order_b));

        ASSERT_TRUE(level.apply_front_fill(llme::Quantity{30}));

        EXPECT_FALSE(level.is_empty());
        EXPECT_EQ(level.query_order_number(), 2);
        EXPECT_EQ(level.query_left().get_quantity(), 120);
        EXPECT_EQ(level.query_price().get_price(), 1025);
        EXPECT_EQ(level.query_direction(), llme::Order::Direction::BUY);

        auto front_id = level.front_id();
        ASSERT_TRUE(front_id.has_value());
        EXPECT_EQ(*front_id, *id_a);
}

TEST(PriceLevelTest, FullyFillFrontOrder) {
        auto price = llme::Price::create_price(1025);
        ASSERT_TRUE(price.has_value());

        auto id_a = llme::OrderId::create_id(90);
        auto id_b = llme::OrderId::create_id(10);
        ASSERT_TRUE(id_a.has_value());
        ASSERT_TRUE(id_b.has_value());

        auto order_a = llme::Order::create_order(*id_a, llme::Quantity{100}, *price,
                                                 llme::Order::Direction::BUY);
        auto order_b = llme::Order::create_order(*id_b, llme::Quantity{50}, *price,
                                                 llme::Order::Direction::BUY);
        ASSERT_TRUE(order_a.has_value());
        ASSERT_TRUE(order_b.has_value());

        llme::PriceLevel level{*price, llme::Order::Direction::BUY};
        ASSERT_TRUE(level.insert(*order_a));
        ASSERT_TRUE(level.insert(*order_b));

        ASSERT_TRUE(level.apply_front_fill(llme::Quantity{100}));

        EXPECT_FALSE(level.is_empty());
        EXPECT_EQ(level.query_order_number(), 1);
        EXPECT_EQ(level.query_left().get_quantity(), 50);
        EXPECT_EQ(level.query_price().get_price(), 1025);
        EXPECT_EQ(level.query_direction(), llme::Order::Direction::BUY);

        auto front_id = level.front_id();
        ASSERT_TRUE(front_id.has_value());
        EXPECT_EQ(*front_id, *id_b);
}

TEST(PriceLevelTest, RejectFillExceedingFrontRemaining) {
        auto price = llme::Price::create_price(1025);
        ASSERT_TRUE(price.has_value());

        auto id_a = llme::OrderId::create_id(90);
        auto id_b = llme::OrderId::create_id(10);
        ASSERT_TRUE(id_a.has_value());
        ASSERT_TRUE(id_b.has_value());

        auto order_a = llme::Order::create_order(*id_a, llme::Quantity{100}, *price,
                                                 llme::Order::Direction::BUY);
        auto order_b = llme::Order::create_order(*id_b, llme::Quantity{50}, *price,
                                                 llme::Order::Direction::BUY);
        ASSERT_TRUE(order_a.has_value());
        ASSERT_TRUE(order_b.has_value());

        llme::PriceLevel level{*price, llme::Order::Direction::BUY};
        ASSERT_TRUE(level.insert(*order_a));
        ASSERT_TRUE(level.insert(*order_b));

        EXPECT_FALSE(level.apply_front_fill(llme::Quantity{120}));

        EXPECT_FALSE(level.is_empty());
        EXPECT_EQ(level.query_order_number(), 2);
        EXPECT_EQ(level.query_left().get_quantity(), 150);
        EXPECT_EQ(level.query_price().get_price(), 1025);
        EXPECT_EQ(level.query_direction(), llme::Order::Direction::BUY);

        auto front_id = level.front_id();
        ASSERT_TRUE(front_id.has_value());
        EXPECT_EQ(*front_id, *id_a);
}

TEST(PriceLevelTest, FillOrdersInFifoOrderUntilEmpty) {
        auto price = llme::Price::create_price(1025);
        ASSERT_TRUE(price.has_value());

        auto id_a = llme::OrderId::create_id(90);
        auto id_b = llme::OrderId::create_id(10);
        ASSERT_TRUE(id_a.has_value());
        ASSERT_TRUE(id_b.has_value());

        auto order_a = llme::Order::create_order(*id_a, llme::Quantity{100}, *price,
                                                 llme::Order::Direction::BUY);
        auto order_b = llme::Order::create_order(*id_b, llme::Quantity{50}, *price,
                                                 llme::Order::Direction::BUY);
        ASSERT_TRUE(order_a.has_value());
        ASSERT_TRUE(order_b.has_value());

        llme::PriceLevel level{*price, llme::Order::Direction::BUY};
        ASSERT_TRUE(level.insert(*order_a));
        ASSERT_TRUE(level.insert(*order_b));

        ASSERT_TRUE(level.apply_front_fill(llme::Quantity{30}));
        EXPECT_EQ(level.query_order_number(), 2);
        EXPECT_EQ(level.query_left().get_quantity(), 120);

        auto front_id = level.front_id();
        ASSERT_TRUE(front_id.has_value());
        EXPECT_EQ(*front_id, *id_a);

        ASSERT_TRUE(level.apply_front_fill(llme::Quantity{70}));
        EXPECT_EQ(level.query_order_number(), 1);
        EXPECT_EQ(level.query_left().get_quantity(), 50);

        front_id = level.front_id();
        ASSERT_TRUE(front_id.has_value());
        EXPECT_EQ(*front_id, *id_b);

        ASSERT_TRUE(level.apply_front_fill(llme::Quantity{50}));

        EXPECT_TRUE(level.is_empty());
        EXPECT_EQ(level.query_order_number(), 0);
        EXPECT_EQ(level.query_left().get_quantity(), 0);
        EXPECT_FALSE(level.front_id().has_value());
        EXPECT_EQ(level.query_price().get_price(), 1025);
        EXPECT_EQ(level.query_direction(), llme::Order::Direction::BUY);
}

TEST(PriceLevelTest, RejectFillAfterLevelIsCleared) {
        auto price = llme::Price::create_price(1025);
        ASSERT_TRUE(price.has_value());

        auto id = llme::OrderId::create_id(90);
        ASSERT_TRUE(id.has_value());

        auto order = llme::Order::create_order(*id, llme::Quantity{100}, *price,
                                               llme::Order::Direction::BUY);
        ASSERT_TRUE(order.has_value());

        llme::PriceLevel level{*price, llme::Order::Direction::BUY};
        ASSERT_TRUE(level.insert(*order));
        ASSERT_TRUE(level.apply_front_fill(llme::Quantity{100}));

        ASSERT_TRUE(level.is_empty());
        ASSERT_EQ(level.query_order_number(), 0);
        ASSERT_EQ(level.query_left().get_quantity(), 0);
        ASSERT_FALSE(level.front_id().has_value());

        EXPECT_FALSE(level.apply_front_fill(llme::Quantity{1}));

        EXPECT_TRUE(level.is_empty());
        EXPECT_EQ(level.query_order_number(), 0);
        EXPECT_EQ(level.query_left().get_quantity(), 0);
        EXPECT_FALSE(level.front_id().has_value());
        EXPECT_EQ(level.query_price().get_price(), 1025);
        EXPECT_EQ(level.query_direction(), llme::Order::Direction::BUY);
}

TEST(PriceLevelTest, CancelFrontAfterPartialFill) {
        auto price = llme::Price::create_price(1025);
        ASSERT_TRUE(price.has_value());

        auto id_a = llme::OrderId::create_id(90);
        auto id_b = llme::OrderId::create_id(10);
        ASSERT_TRUE(id_a.has_value());
        ASSERT_TRUE(id_b.has_value());

        auto order_a = llme::Order::create_order(*id_a, llme::Quantity{100}, *price,
                                                 llme::Order::Direction::BUY);
        auto order_b = llme::Order::create_order(*id_b, llme::Quantity{50}, *price,
                                                 llme::Order::Direction::BUY);
        ASSERT_TRUE(order_a.has_value());
        ASSERT_TRUE(order_b.has_value());

        llme::PriceLevel level{*price, llme::Order::Direction::BUY};
        ASSERT_TRUE(level.insert(*order_a));
        ASSERT_TRUE(level.insert(*order_b));

        ASSERT_TRUE(level.apply_front_fill(llme::Quantity{30}));
        EXPECT_EQ(level.query_left().get_quantity(), 120);
        EXPECT_EQ(level.query_order_number(), 2);

        auto canceled_quantity = level.cancel(*id_a);
        ASSERT_TRUE(canceled_quantity.has_value());
        EXPECT_EQ(canceled_quantity->get_quantity(), 70);

        EXPECT_FALSE(level.is_empty());
        EXPECT_EQ(level.query_order_number(), 1);
        EXPECT_EQ(level.query_left().get_quantity(), 50);
        EXPECT_EQ(level.query_price().get_price(), 1025);
        EXPECT_EQ(level.query_direction(), llme::Order::Direction::BUY);

        auto front_id = level.front_id();
        ASSERT_TRUE(front_id.has_value());
        EXPECT_EQ(*front_id, *id_b);
}

TEST(PriceLevelTest, TestInsertWithHandle)
{
        auto price = llme::Price::create_price(1025);
        ASSERT_TRUE(price.has_value());

        auto id = llme::OrderId::create_id(42);
        ASSERT_TRUE(id.has_value());

        auto order = llme::Order::create_order(*id, llme::Quantity{100}, *price,
                                               llme::Order::Direction::BUY);
        ASSERT_TRUE(order.has_value());

        llme::PriceLevel level{*price, llme::Order::Direction::BUY};
        std::optional<llme::PriceLevel::OrderHandle> oh = level.insert_with_handle(*order);
        ASSERT_TRUE(oh.has_value());
        EXPECT_EQ(oh->id().id(), 42);
        EXPECT_EQ(oh->left().get_quantity(), 100);
        EXPECT_EQ(level.query_order_number(), 1);
        EXPECT_EQ(level.query_left().get_quantity(), 100);
}

TEST(PriceLevelTest, RejectDuplicateIdWithHandle) {
    auto price = llme::Price::create_price(1025);
    auto id = llme::OrderId::create_id(42);
    ASSERT_TRUE(price.has_value());
    ASSERT_TRUE(id.has_value());

    auto order = llme::Order::create_order(
        *id, llme::Quantity{100}, *price, llme::Order::Direction::BUY);
    auto duplicate = llme::Order::create_order(
        *id, llme::Quantity{50}, *price, llme::Order::Direction::BUY);
    ASSERT_TRUE(order.has_value());
    ASSERT_TRUE(duplicate.has_value());

    llme::PriceLevel level{*price, llme::Order::Direction::BUY};
    auto original_handle = level.insert_with_handle(*order);
    ASSERT_TRUE(original_handle.has_value());

    auto rejected_handle = level.insert_with_handle(*duplicate);
    EXPECT_FALSE(rejected_handle.has_value());

    EXPECT_EQ(original_handle->id(), *id);
    EXPECT_EQ(original_handle->left().get_quantity(), 100);
    EXPECT_FALSE(level.is_empty());
    EXPECT_EQ(level.query_order_number(), 1);
    EXPECT_EQ(level.query_left().get_quantity(), 100);
    EXPECT_EQ(level.query_price(), *price);
    EXPECT_EQ(level.query_direction(), llme::Order::Direction::BUY);

    auto front_id = level.front_id();
    ASSERT_TRUE(front_id.has_value());
    EXPECT_EQ(*front_id, *id);
}

TEST(PriceLevelTest, RejectMismatchedPriceWithHandle) {
    auto level_price = llme::Price::create_price(1025);
    auto order_price = llme::Price::create_price(1026);
    auto id = llme::OrderId::create_id(42);
    ASSERT_TRUE(level_price.has_value());
    ASSERT_TRUE(order_price.has_value());
    ASSERT_TRUE(id.has_value());

    auto order = llme::Order::create_order(
        *id, llme::Quantity{100}, *order_price,
        llme::Order::Direction::BUY);
    ASSERT_TRUE(order.has_value());

    llme::PriceLevel level{*level_price, llme::Order::Direction::BUY};

    auto handle = level.insert_with_handle(*order);
    EXPECT_FALSE(handle.has_value());

    EXPECT_TRUE(level.is_empty());
    EXPECT_EQ(level.query_order_number(), 0);
    EXPECT_EQ(level.query_left().get_quantity(), 0);
    EXPECT_FALSE(level.front_id().has_value());
    EXPECT_EQ(level.query_price(), *level_price);
    EXPECT_EQ(level.query_direction(), llme::Order::Direction::BUY);
}

TEST(PriceLevelTest, RejectMismatchedDirectionWithHandle) {
    auto price = llme::Price::create_price(1025);
    auto id = llme::OrderId::create_id(42);
    ASSERT_TRUE(price.has_value());
    ASSERT_TRUE(id.has_value());

    auto order = llme::Order::create_order(
        *id, llme::Quantity{100}, *price, llme::Order::Direction::SELL);
    ASSERT_TRUE(order.has_value());

    llme::PriceLevel level{*price, llme::Order::Direction::BUY};
    auto handle = level.insert_with_handle(*order);

    EXPECT_FALSE(handle.has_value());
    EXPECT_TRUE(level.is_empty());
    EXPECT_EQ(level.query_order_number(), 0);
    EXPECT_EQ(level.query_left().get_quantity(), 0);
    EXPECT_FALSE(level.front_id().has_value());
    EXPECT_EQ(level.query_price(), *price);
    EXPECT_EQ(level.query_direction(), llme::Order::Direction::BUY);
}

TEST(PriceLevelTest, RejectZeroRemainingWithHandle) {
    auto price = llme::Price::create_price(1025);
    auto id = llme::OrderId::create_id(42);
    ASSERT_TRUE(price.has_value());
    ASSERT_TRUE(id.has_value());

    auto order = llme::Order::create_order(
        *id, llme::Quantity{100}, *price, llme::Order::Direction::BUY);
    ASSERT_TRUE(order.has_value());
    ASSERT_TRUE(order->apply_fill(llme::Quantity{100}));
    ASSERT_EQ(order->query_left().get_quantity(), 0);

    llme::PriceLevel level{*price, llme::Order::Direction::BUY};
    auto handle = level.insert_with_handle(*order);

    EXPECT_FALSE(handle.has_value());
    EXPECT_TRUE(level.is_empty());
    EXPECT_EQ(level.query_order_number(), 0);
    EXPECT_EQ(level.query_left().get_quantity(), 0);
    EXPECT_FALSE(level.front_id().has_value());
    EXPECT_EQ(level.query_price(), *price);
    EXPECT_EQ(level.query_direction(), llme::Order::Direction::BUY);
}

TEST(PriceLevelTest, HandleRemainsValidAfterAnotherInsertion) {
    auto price = llme::Price::create_price(1025);
    auto id_a = llme::OrderId::create_id(90);
    auto id_b = llme::OrderId::create_id(10);
    ASSERT_TRUE(price.has_value());
    ASSERT_TRUE(id_a.has_value());
    ASSERT_TRUE(id_b.has_value());

    auto order_a = llme::Order::create_order(
        *id_a, llme::Quantity{100}, *price, llme::Order::Direction::BUY);
    auto order_b = llme::Order::create_order(
        *id_b, llme::Quantity{50}, *price, llme::Order::Direction::BUY);
    ASSERT_TRUE(order_a.has_value());
    ASSERT_TRUE(order_b.has_value());

    llme::PriceLevel level{*price, llme::Order::Direction::BUY};
    auto handle_a = level.insert_with_handle(*order_a);
    ASSERT_TRUE(handle_a.has_value());

    auto handle_b = level.insert_with_handle(*order_b);
    ASSERT_TRUE(handle_b.has_value());

    EXPECT_EQ(handle_a->id(), *id_a);
    EXPECT_EQ(handle_a->left().get_quantity(), 100);
    EXPECT_EQ(handle_b->id(), *id_b);
    EXPECT_EQ(handle_b->left().get_quantity(), 50);
    EXPECT_EQ(level.query_order_number(), 2);
    EXPECT_EQ(level.query_left().get_quantity(), 150);

    auto front_id = level.front_id();
    ASSERT_TRUE(front_id.has_value());
    EXPECT_EQ(*front_id, *id_a);
}

TEST(PriceLevelTest, HandleRemainsValidAfterAnotherOrderIsCanceled) {
    auto price = llme::Price::create_price(1025);
    auto id_a = llme::OrderId::create_id(90);
    auto id_b = llme::OrderId::create_id(10);
    ASSERT_TRUE(price.has_value());
    ASSERT_TRUE(id_a.has_value());
    ASSERT_TRUE(id_b.has_value());

    auto order_a = llme::Order::create_order(
        *id_a, llme::Quantity{100}, *price, llme::Order::Direction::BUY);
    auto order_b = llme::Order::create_order(
        *id_b, llme::Quantity{50}, *price, llme::Order::Direction::BUY);
    ASSERT_TRUE(order_a.has_value());
    ASSERT_TRUE(order_b.has_value());

    llme::PriceLevel level{*price, llme::Order::Direction::BUY};
    ASSERT_TRUE(level.insert(*order_a));
    auto handle_b = level.insert_with_handle(*order_b);
    ASSERT_TRUE(handle_b.has_value());

    auto canceled = level.cancel(*id_a);
    ASSERT_TRUE(canceled.has_value());
    EXPECT_EQ(canceled->get_quantity(), 100);

    EXPECT_EQ(handle_b->id(), *id_b);
    EXPECT_EQ(handle_b->left().get_quantity(), 50);
    EXPECT_FALSE(level.is_empty());
    EXPECT_EQ(level.query_order_number(), 1);
    EXPECT_EQ(level.query_left().get_quantity(), 50);

    auto front_id = level.front_id();
    ASSERT_TRUE(front_id.has_value());
    EXPECT_EQ(*front_id, *id_b);
}

TEST(PriceLevelTest, HandleReadsUpdatedRemainingAfterPartialFill) {
    auto price = llme::Price::create_price(1025);
    auto id = llme::OrderId::create_id(42);
    ASSERT_TRUE(price.has_value());
    ASSERT_TRUE(id.has_value());

    auto order = llme::Order::create_order(
        *id, llme::Quantity{100}, *price, llme::Order::Direction::BUY);
    ASSERT_TRUE(order.has_value());

    llme::PriceLevel level{*price, llme::Order::Direction::BUY};
    auto handle = level.insert_with_handle(*order);
    ASSERT_TRUE(handle.has_value());

    ASSERT_TRUE(level.apply_front_fill(llme::Quantity{30}));

    EXPECT_EQ(handle->id(), *id);
    EXPECT_EQ(handle->left().get_quantity(), 70);
    EXPECT_FALSE(level.is_empty());
    EXPECT_EQ(level.query_order_number(), 1);
    EXPECT_EQ(level.query_left().get_quantity(), 70);

    auto front_id = level.front_id();
    ASSERT_TRUE(front_id.has_value());
    EXPECT_EQ(*front_id, *id);
}


TEST(OrderCmdTest, IdWithAddCommand) {
        std::optional<llme::OrderId> aicid = llme::OrderId::create_id(10);
        ASSERT_TRUE(aicid.has_value());
        std::optional<llme::Price> aicprice = llme::Price::create_price(100);
        ASSERT_TRUE(aicprice.has_value());
        llme::AddLimitCommand aic{*aicid, *aicprice, llme::Quantity(80),
                                  llme::Order::Direction::BUY};
        llme::OrderCommand oc = aic;
        llme::OrderId id = std::visit(llme::CommandIdReader(), oc);
        EXPECT_EQ(id.id(), 10);
}

TEST(OrderCmdTest, IdWithCancelCommand) {
        std::optional<llme::OrderId> ccid = llme::OrderId::create_id(20);
        ASSERT_TRUE(ccid.has_value());
        llme::CancelCommand cc{*ccid};
        llme::OrderCommand oc = cc;
        llme::OrderId id = std::visit(llme::CommandIdReader(), oc);
        EXPECT_EQ(id.id(), 20);
}

TEST(CommandProcessingTest, CheckCancelSuccess) {
        auto price = llme::Price::create_price(1025);
        ASSERT_TRUE(price.has_value());
        llme::PriceLevel level(*price, llme::Order::Direction::BUY);

        auto id = llme::OrderId::create_id(42);
        ASSERT_TRUE(id.has_value());

        llme::Quantity initial_quantity(100);

        auto order =
            llme::Order::create_order(*id, initial_quantity, *price, llme::Order::Direction::BUY);
        ASSERT_TRUE(order.has_value());

        bool insert_succeeded = level.insert(*order);
        ASSERT_TRUE(insert_succeeded);

        llme::CancelCommand cc{*id};

        llme::CancelEvent cancel_succeeded = llme::process_cancel(level, cc, 1);
        llme::CancelSuccess *CancelSuccessPtr = std::get_if<llme::CancelSuccess>(&cancel_succeeded);
        ASSERT_TRUE(CancelSuccessPtr);
        EXPECT_EQ(CancelSuccessPtr->input_seq, 1);
        EXPECT_EQ(CancelSuccessPtr->id.id(), 42);
        EXPECT_EQ(CancelSuccessPtr->canceled_quantity.get_quantity(), 100);
        EXPECT_TRUE(level.is_empty());
        EXPECT_EQ(level.query_left().get_quantity(), 0);
        EXPECT_EQ(level.query_order_number(), 0);
}

TEST(CommandProcessingTest, CancelMissingOrderProducesFailure) {
        auto price = llme::Price::create_price(1025);
        ASSERT_TRUE(price.has_value());

        auto existing_id = llme::OrderId::create_id(42);
        auto missing_id = llme::OrderId::create_id(99);
        ASSERT_TRUE(existing_id.has_value());
        ASSERT_TRUE(missing_id.has_value());

        auto order = llme::Order::create_order(*existing_id, llme::Quantity{100}, *price,
                                               llme::Order::Direction::BUY);
        ASSERT_TRUE(order.has_value());

        llme::PriceLevel level{*price, llme::Order::Direction::BUY};
        ASSERT_TRUE(level.insert(*order));

        llme::CancelCommand command{*missing_id};
        auto event = llme::process_cancel(level, command, 1);

        auto *failure = std::get_if<llme::CancelFailure>(&event);
        ASSERT_NE(failure, nullptr);
        EXPECT_EQ(failure->input_seq, 1);
        EXPECT_EQ(failure->id, *missing_id);
        EXPECT_EQ(failure->reason, llme::Failure::ORDER_NOT_FOUND);

        EXPECT_FALSE(level.is_empty());
        EXPECT_EQ(level.query_order_number(), 1);
        EXPECT_EQ(level.query_left().get_quantity(), 100);
        EXPECT_EQ(level.query_price().get_price(), 1025);
        EXPECT_EQ(level.query_direction(), llme::Order::Direction::BUY);

        auto front_id = level.front_id();
        ASSERT_TRUE(front_id.has_value());
        EXPECT_EQ(*front_id, *existing_id);
}

TEST(CommandProcessingTest, CancelPartiallyFilledOrderReportsRemaining) {
        auto price = llme::Price::create_price(1025);
        ASSERT_TRUE(price.has_value());

        auto id = llme::OrderId::create_id(42);
        ASSERT_TRUE(id.has_value());

        auto order = llme::Order::create_order(*id, llme::Quantity{100}, *price,
                                               llme::Order::Direction::BUY);
        ASSERT_TRUE(order.has_value());

        llme::PriceLevel level{*price, llme::Order::Direction::BUY};
        ASSERT_TRUE(level.insert(*order));
        ASSERT_TRUE(level.apply_front_fill(llme::Quantity{30}));
        ASSERT_EQ(level.query_left().get_quantity(), 70);

        llme::CancelCommand command{*id};
        auto event = llme::process_cancel(level, command, 1);

        auto *success = std::get_if<llme::CancelSuccess>(&event);
        ASSERT_NE(success, nullptr);
        EXPECT_EQ(success->input_seq, 1);
        EXPECT_EQ(success->id, *id);
        EXPECT_EQ(success->canceled_quantity.get_quantity(), 70);

        EXPECT_TRUE(level.is_empty());
        EXPECT_EQ(level.query_order_number(), 0);
        EXPECT_EQ(level.query_left().get_quantity(), 0);
        EXPECT_FALSE(level.front_id().has_value());
        EXPECT_EQ(level.query_price().get_price(), 1025);
        EXPECT_EQ(level.query_direction(), llme::Order::Direction::BUY);
}


