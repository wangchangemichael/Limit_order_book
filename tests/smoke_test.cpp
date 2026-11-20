#include "llme/command_processing.hpp"
#include "llme/order.hpp"
#include "llme/order_book.hpp"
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

TEST(PriceLevelTest, TestInsertWithHandle) {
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

        auto order = llme::Order::create_order(*id, llme::Quantity{100}, *price,
                                               llme::Order::Direction::BUY);
        auto duplicate =
            llme::Order::create_order(*id, llme::Quantity{50}, *price, llme::Order::Direction::BUY);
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

        auto order = llme::Order::create_order(*id, llme::Quantity{100}, *order_price,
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

        auto order = llme::Order::create_order(*id, llme::Quantity{100}, *price,
                                               llme::Order::Direction::SELL);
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

        auto order = llme::Order::create_order(*id, llme::Quantity{100}, *price,
                                               llme::Order::Direction::BUY);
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

        auto order_a = llme::Order::create_order(*id_a, llme::Quantity{100}, *price,
                                                 llme::Order::Direction::BUY);
        auto order_b = llme::Order::create_order(*id_b, llme::Quantity{50}, *price,
                                                 llme::Order::Direction::BUY);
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

        auto order_a = llme::Order::create_order(*id_a, llme::Quantity{100}, *price,
                                                 llme::Order::Direction::BUY);
        auto order_b = llme::Order::create_order(*id_b, llme::Quantity{50}, *price,
                                                 llme::Order::Direction::BUY);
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

        auto order = llme::Order::create_order(*id, llme::Quantity{100}, *price,
                                               llme::Order::Direction::BUY);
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

TEST(PriceLevelTest, CancelWithOrderHandle) {

        auto price = llme::Price::create_price(1025);
        auto id = llme::OrderId::create_id(42);
        ASSERT_TRUE(price.has_value());
        ASSERT_TRUE(id.has_value());

        auto order = llme::Order::create_order(*id, llme::Quantity{100}, *price,
                                               llme::Order::Direction::BUY);
        ASSERT_TRUE(order.has_value());

        llme::PriceLevel level{*price, llme::Order::Direction::BUY};
        auto handle = level.insert_with_handle(*order);
        ASSERT_TRUE(handle.has_value());

        EXPECT_EQ(handle->id(), *id);
        EXPECT_EQ(handle->left().get_quantity(), 100);
        EXPECT_FALSE(level.is_empty());
        EXPECT_EQ(level.query_order_number(), 1);
        EXPECT_EQ(level.query_left().get_quantity(), 100);

        llme::Quantity canceled_amount = level.cancel(*handle);
        ASSERT_EQ(canceled_amount.get_quantity(), 100);
        EXPECT_TRUE(level.is_empty());
        EXPECT_EQ(level.query_order_number(), 0);
        EXPECT_EQ(level.query_left().get_quantity(), 0);

        auto front_id = level.front_id();
        ASSERT_FALSE(front_id.has_value());
        EXPECT_EQ(level.query_price(), *price);
        EXPECT_EQ(level.query_direction(), llme::Order::Direction::BUY);
}

TEST(PriceLevelTest, CancelFrontUsingHandle) {
        auto price = llme::Price::create_price(1025);
        auto id_a = llme::OrderId::create_id(90);
        auto id_b = llme::OrderId::create_id(10);
        ASSERT_TRUE(price.has_value());
        ASSERT_TRUE(id_a.has_value());
        ASSERT_TRUE(id_b.has_value());

        auto order_a = llme::Order::create_order(*id_a, llme::Quantity{100}, *price,
                                                 llme::Order::Direction::BUY);
        auto order_b = llme::Order::create_order(*id_b, llme::Quantity{50}, *price,
                                                 llme::Order::Direction::BUY);
        ASSERT_TRUE(order_a.has_value());
        ASSERT_TRUE(order_b.has_value());

        llme::PriceLevel level{*price, llme::Order::Direction::BUY};
        auto handle_a = level.insert_with_handle(*order_a);
        auto handle_b = level.insert_with_handle(*order_b);
        ASSERT_TRUE(handle_a.has_value());
        ASSERT_TRUE(handle_b.has_value());

        auto canceled = level.cancel(*handle_a);

        EXPECT_EQ(canceled.get_quantity(), 100);
        EXPECT_FALSE(level.is_empty());
        EXPECT_EQ(level.query_order_number(), 1);
        EXPECT_EQ(level.query_left().get_quantity(), 50);
        EXPECT_EQ(level.query_price(), *price);
        EXPECT_EQ(level.query_direction(), llme::Order::Direction::BUY);

        auto front_id = level.front_id();
        ASSERT_TRUE(front_id.has_value());
        EXPECT_EQ(*front_id, *id_b);
        EXPECT_EQ(handle_b->id(), *id_b);
        EXPECT_EQ(handle_b->left().get_quantity(), 50);
}

TEST(PriceLevelTest, CancelMiddleUsingHandle) {
        auto price = llme::Price::create_price(1025);
        auto id_a = llme::OrderId::create_id(90);
        auto id_b = llme::OrderId::create_id(10);
        auto id_c = llme::OrderId::create_id(40);
        ASSERT_TRUE(price.has_value());
        ASSERT_TRUE(id_a.has_value());
        ASSERT_TRUE(id_b.has_value());
        ASSERT_TRUE(id_c.has_value());

        auto order_a = llme::Order::create_order(*id_a, llme::Quantity{100}, *price,
                                                 llme::Order::Direction::BUY);
        auto order_b = llme::Order::create_order(*id_b, llme::Quantity{50}, *price,
                                                 llme::Order::Direction::BUY);
        auto order_c = llme::Order::create_order(*id_c, llme::Quantity{30}, *price,
                                                 llme::Order::Direction::BUY);
        ASSERT_TRUE(order_a.has_value());
        ASSERT_TRUE(order_b.has_value());
        ASSERT_TRUE(order_c.has_value());

        llme::PriceLevel level{*price, llme::Order::Direction::BUY};
        auto handle_a = level.insert_with_handle(*order_a);
        auto handle_b = level.insert_with_handle(*order_b);
        auto handle_c = level.insert_with_handle(*order_c);
        ASSERT_TRUE(handle_a.has_value());
        ASSERT_TRUE(handle_b.has_value());
        ASSERT_TRUE(handle_c.has_value());

        auto canceled = level.cancel(*handle_b);
        EXPECT_EQ(canceled.get_quantity(), 50);
        EXPECT_FALSE(level.is_empty());
        EXPECT_EQ(level.query_order_number(), 2);
        EXPECT_EQ(level.query_left().get_quantity(), 130);
        EXPECT_EQ(level.query_price(), *price);
        EXPECT_EQ(level.query_direction(), llme::Order::Direction::BUY);

        auto front_id = level.front_id();
        ASSERT_TRUE(front_id.has_value());
        EXPECT_EQ(*front_id, *id_a);
        EXPECT_EQ(handle_a->left().get_quantity(), 100);
        EXPECT_EQ(handle_c->left().get_quantity(), 30);

        auto canceled_a = level.cancel(*handle_a);
        EXPECT_EQ(canceled_a.get_quantity(), 100);

        front_id = level.front_id();
        ASSERT_TRUE(front_id.has_value());
        EXPECT_EQ(*front_id, *id_c);
        EXPECT_EQ(level.query_order_number(), 1);
        EXPECT_EQ(level.query_left().get_quantity(), 30);
}

TEST(PriceLevelTest, CancelTailUsingHandle) {
        auto price = llme::Price::create_price(1025);
        auto id_a = llme::OrderId::create_id(90);
        auto id_b = llme::OrderId::create_id(10);
        auto id_c = llme::OrderId::create_id(40);
        ASSERT_TRUE(price.has_value());
        ASSERT_TRUE(id_a.has_value());
        ASSERT_TRUE(id_b.has_value());
        ASSERT_TRUE(id_c.has_value());

        auto order_a = llme::Order::create_order(*id_a, llme::Quantity{100}, *price,
                                                 llme::Order::Direction::BUY);
        auto order_b = llme::Order::create_order(*id_b, llme::Quantity{50}, *price,
                                                 llme::Order::Direction::BUY);
        auto order_c = llme::Order::create_order(*id_c, llme::Quantity{30}, *price,
                                                 llme::Order::Direction::BUY);
        ASSERT_TRUE(order_a.has_value());
        ASSERT_TRUE(order_b.has_value());
        ASSERT_TRUE(order_c.has_value());

        llme::PriceLevel level{*price, llme::Order::Direction::BUY};
        auto handle_a = level.insert_with_handle(*order_a);
        auto handle_b = level.insert_with_handle(*order_b);
        auto handle_c = level.insert_with_handle(*order_c);
        ASSERT_TRUE(handle_a.has_value());
        ASSERT_TRUE(handle_b.has_value());
        ASSERT_TRUE(handle_c.has_value());

        auto canceled = level.cancel(*handle_c);
        EXPECT_EQ(canceled.get_quantity(), 30);
        EXPECT_FALSE(level.is_empty());
        EXPECT_EQ(level.query_order_number(), 2);
        EXPECT_EQ(level.query_left().get_quantity(), 150);
        EXPECT_EQ(level.query_price(), *price);
        EXPECT_EQ(level.query_direction(), llme::Order::Direction::BUY);

        auto front_id = level.front_id();
        ASSERT_TRUE(front_id.has_value());
        EXPECT_EQ(*front_id, *id_a);

        auto canceled_a = level.cancel(*handle_a);
        EXPECT_EQ(canceled_a.get_quantity(), 100);

        front_id = level.front_id();
        ASSERT_TRUE(front_id.has_value());
        EXPECT_EQ(*front_id, *id_b);
        EXPECT_EQ(handle_b->left().get_quantity(), 50);
        EXPECT_EQ(level.query_order_number(), 1);
        EXPECT_EQ(level.query_left().get_quantity(), 50);
}

TEST(PriceLevelTest, CancelPartiallyFilledOrderUsingHandle) {
        auto price = llme::Price::create_price(1025);
        auto id = llme::OrderId::create_id(42);
        ASSERT_TRUE(price.has_value());
        ASSERT_TRUE(id.has_value());

        auto order = llme::Order::create_order(*id, llme::Quantity{100}, *price,
                                               llme::Order::Direction::BUY);
        ASSERT_TRUE(order.has_value());

        llme::PriceLevel level{*price, llme::Order::Direction::BUY};
        auto handle = level.insert_with_handle(*order);
        ASSERT_TRUE(handle.has_value());

        ASSERT_TRUE(level.apply_front_fill(llme::Quantity{30}));
        ASSERT_EQ(handle->left().get_quantity(), 70);
        ASSERT_EQ(level.query_left().get_quantity(), 70);

        auto canceled = level.cancel(*handle);

        EXPECT_EQ(canceled.get_quantity(), 70);
        EXPECT_TRUE(level.is_empty());
        EXPECT_EQ(level.query_order_number(), 0);
        EXPECT_EQ(level.query_left().get_quantity(), 0);
        EXPECT_FALSE(level.front_id().has_value());
        EXPECT_EQ(level.query_price(), *price);
        EXPECT_EQ(level.query_direction(), llme::Order::Direction::BUY);
}

TEST(PriceLevelTest, SurvivingHandleCanQueryAndCancel) {
        auto price = llme::Price::create_price(1025);
        auto id_a = llme::OrderId::create_id(90);
        auto id_b = llme::OrderId::create_id(10);
        ASSERT_TRUE(price.has_value());
        ASSERT_TRUE(id_a.has_value());
        ASSERT_TRUE(id_b.has_value());

        auto order_a = llme::Order::create_order(*id_a, llme::Quantity{100}, *price,
                                                 llme::Order::Direction::BUY);
        auto order_b = llme::Order::create_order(*id_b, llme::Quantity{50}, *price,
                                                 llme::Order::Direction::BUY);
        ASSERT_TRUE(order_a.has_value());
        ASSERT_TRUE(order_b.has_value());

        llme::PriceLevel level{*price, llme::Order::Direction::BUY};
        auto handle_a = level.insert_with_handle(*order_a);
        auto handle_b = level.insert_with_handle(*order_b);
        ASSERT_TRUE(handle_a.has_value());
        ASSERT_TRUE(handle_b.has_value());

        auto canceled_a = level.cancel(*handle_a);
        EXPECT_EQ(canceled_a.get_quantity(), 100);

        EXPECT_EQ(handle_b->id(), *id_b);
        EXPECT_EQ(handle_b->left().get_quantity(), 50);
        EXPECT_EQ(level.query_order_number(), 1);
        EXPECT_EQ(level.query_left().get_quantity(), 50);

        auto canceled_b = level.cancel(*handle_b);
        EXPECT_EQ(canceled_b.get_quantity(), 50);

        EXPECT_TRUE(level.is_empty());
        EXPECT_EQ(level.query_order_number(), 0);
        EXPECT_EQ(level.query_left().get_quantity(), 0);
        EXPECT_FALSE(level.front_id().has_value());
        EXPECT_EQ(level.query_price(), *price);
        EXPECT_EQ(level.query_direction(), llme::Order::Direction::BUY);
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

TEST(OrderBookTest, EmptyBookNoBestBidOrAsk) {
        llme::OrderBook order_book;
        auto best_bid_res = order_book.best_bid();
        auto best_ask_res = order_book.best_ask();
        ASSERT_FALSE(best_bid_res.has_value());
        ASSERT_FALSE(best_ask_res.has_value());
}

TEST(OrderBookTest, AddBidToEmptyBook) {
        llme::OrderBook order_book;
        std::optional<llme::OrderId> id = llme::OrderId::create_id(42);
        ASSERT_TRUE(id.has_value());
        std::optional<llme::Price> price = llme::Price::create_price(1025);
        ASSERT_TRUE(price.has_value());
        llme::Quantity total_quantity(100);
        llme::AddLimitCommand alc{*id, *price, total_quantity, llme::Order::Direction::BUY};
        std::vector<llme::Event> events = order_book.add_limit(alc, 1);
        ASSERT_EQ(events.size(), 2);
        llme::Event first_event{events[0]};
        llme::Event second_event{events[1]};
        ASSERT_TRUE(std::holds_alternative<llme::OrderAccepted>(first_event.payload));
        ASSERT_TRUE(std::holds_alternative<llme::OrderRested>(second_event.payload));

        ASSERT_EQ(first_event.input_seq, 1);
        ASSERT_EQ(second_event.input_seq, 1);

        ASSERT_EQ(first_event.event_seq, 1);
        ASSERT_EQ(second_event.event_seq, 2);

        auto best_bid = order_book.best_bid();
        ASSERT_TRUE(best_bid.has_value());
        ASSERT_EQ(*best_bid, *price);
        ASSERT_FALSE(order_book.best_ask().has_value());
        ASSERT_TRUE(order_book.contains(*id));
        auto remaining_quantity_res = order_book.remaining_quantity(*id);
        ASSERT_TRUE(remaining_quantity_res.has_value());

        ASSERT_EQ(remaining_quantity_res->get_quantity(), 100);

        auto &first_payload = std::get<llme::OrderAccepted>(first_event.payload);
        auto &second_payload = std::get<llme::OrderRested>(second_event.payload);

        ASSERT_EQ(first_payload.order_id.id(), 42);
        ASSERT_EQ(first_payload.direction, llme::Order::Direction::BUY);
        ASSERT_EQ(first_payload.price.get_price(), 1025);
        ASSERT_EQ(first_payload.original_quantity.get_quantity(), 100);

        ASSERT_EQ(second_payload.order_id.id(), 42);
        ASSERT_EQ(second_payload.direction, llme::Order::Direction::BUY);
        ASSERT_EQ(second_payload.price.get_price(), 1025);
        ASSERT_EQ(second_payload.remaining_quantity.get_quantity(), 100);
}

TEST(OrderBookTest, AddAskToEmptyBook) {
        llme::OrderBook book;

        auto id = llme::OrderId::create_id(42);
        auto price = llme::Price::create_price(1025);
        ASSERT_TRUE(id.has_value());
        ASSERT_TRUE(price.has_value());

        llme::AddLimitCommand command{*id, *price, llme::Quantity{100},
                                      llme::Order::Direction::SELL};

        auto events = book.add_limit(command, 1);
        ASSERT_EQ(events.size(), 2);

        auto *accepted = std::get_if<llme::OrderAccepted>(&events[0].payload);
        auto *rested = std::get_if<llme::OrderRested>(&events[1].payload);
        ASSERT_NE(accepted, nullptr);
        ASSERT_NE(rested, nullptr);

        EXPECT_EQ(events[0].input_seq, 1);
        EXPECT_EQ(events[1].input_seq, 1);
        EXPECT_EQ(events[0].event_seq, 1);
        EXPECT_EQ(events[1].event_seq, 2);

        EXPECT_EQ(accepted->order_id, *id);
        EXPECT_EQ(accepted->direction, llme::Order::Direction::SELL);
        EXPECT_EQ(accepted->price, *price);
        EXPECT_EQ(accepted->original_quantity.get_quantity(), 100);

        EXPECT_EQ(rested->order_id, *id);
        EXPECT_EQ(rested->direction, llme::Order::Direction::SELL);
        EXPECT_EQ(rested->price, *price);
        EXPECT_EQ(rested->remaining_quantity.get_quantity(), 100);

        auto best_ask = book.best_ask();
        ASSERT_TRUE(best_ask.has_value());
        EXPECT_EQ(*best_ask, *price);
        EXPECT_FALSE(book.best_bid().has_value());

        EXPECT_TRUE(book.contains(*id));
        auto remaining = book.remaining_quantity(*id);
        ASSERT_TRUE(remaining.has_value());
        EXPECT_EQ(remaining->get_quantity(), 100);
}

TEST(OrderBookTest, AddNonCrossingBidAndAsk) {
        llme::OrderBook book;

        auto bid_id = llme::OrderId::create_id(1);
        auto ask_id = llme::OrderId::create_id(2);
        auto bid_price = llme::Price::create_price(1000);
        auto ask_price = llme::Price::create_price(1010);
        ASSERT_TRUE(bid_id.has_value());
        ASSERT_TRUE(ask_id.has_value());
        ASSERT_TRUE(bid_price.has_value());
        ASSERT_TRUE(ask_price.has_value());

        auto bid_events =
            book.add_limit(llme::AddLimitCommand{*bid_id, *bid_price, llme::Quantity{100},
                                                 llme::Order::Direction::BUY},
                           1);
        auto ask_events =
            book.add_limit(llme::AddLimitCommand{*ask_id, *ask_price, llme::Quantity{50},
                                                 llme::Order::Direction::SELL},
                           2);
        ASSERT_EQ(bid_events.size(), 2);
        ASSERT_EQ(ask_events.size(), 2);
        EXPECT_TRUE(std::holds_alternative<llme::OrderAccepted>(bid_events[0].payload));
        EXPECT_TRUE(std::holds_alternative<llme::OrderRested>(bid_events[1].payload));
        EXPECT_TRUE(std::holds_alternative<llme::OrderAccepted>(ask_events[0].payload));
        EXPECT_TRUE(std::holds_alternative<llme::OrderRested>(ask_events[1].payload));

        EXPECT_EQ(bid_events[0].event_seq, 1);
        EXPECT_EQ(bid_events[1].event_seq, 2);
        EXPECT_EQ(ask_events[0].event_seq, 3);
        EXPECT_EQ(ask_events[1].event_seq, 4);
        EXPECT_EQ(bid_events[0].input_seq, 1);
        EXPECT_EQ(bid_events[1].input_seq, 1);
        EXPECT_EQ(ask_events[0].input_seq, 2);
        EXPECT_EQ(ask_events[1].input_seq, 2);

        auto best_bid = book.best_bid();
        auto best_ask = book.best_ask();
        ASSERT_TRUE(best_bid.has_value());
        ASSERT_TRUE(best_ask.has_value());
        EXPECT_EQ(*best_bid, *bid_price);
        EXPECT_EQ(*best_ask, *ask_price);
        EXPECT_TRUE(*best_bid < *best_ask);

        EXPECT_TRUE(book.contains(*bid_id));
        EXPECT_TRUE(book.contains(*ask_id));
        auto bid_remaining = book.remaining_quantity(*bid_id);
        auto ask_remaining = book.remaining_quantity(*ask_id);
        ASSERT_TRUE(bid_remaining.has_value());
        ASSERT_TRUE(ask_remaining.has_value());
        EXPECT_EQ(bid_remaining->get_quantity(), 100);
        EXPECT_EQ(ask_remaining->get_quantity(), 50);
}

TEST(OrderBookTest, SelectBestPricesAcrossMultipleLevels) {
        llme::OrderBook book;

        struct Input {
                std::uint64_t id;
                std::int64_t price;
                llme::Order::Direction direction;
        };

        const Input inputs[] = {
            {1, 1000, llme::Order::Direction::BUY},  {2, 1002, llme::Order::Direction::BUY},
            {3, 1001, llme::Order::Direction::BUY},  {4, 1010, llme::Order::Direction::SELL},
            {5, 1008, llme::Order::Direction::SELL}, {6, 1009, llme::Order::Direction::SELL},
        };

        std::uint64_t input_seq = 1;
        for (const auto &input : inputs) {
                auto id = llme::OrderId::create_id(input.id);
                auto price = llme::Price::create_price(input.price);
                ASSERT_TRUE(id.has_value());
                ASSERT_TRUE(price.has_value());

                auto events = book.add_limit(
                    llme::AddLimitCommand{*id, *price, llme::Quantity{10}, input.direction},
                    input_seq);

                ASSERT_EQ(events.size(), 2);
                auto *accepted = std::get_if<llme::OrderAccepted>(&events[0].payload);
                auto *rested = std::get_if<llme::OrderRested>(&events[1].payload);
                ASSERT_NE(accepted, nullptr);
                ASSERT_NE(rested, nullptr);

                EXPECT_EQ(accepted->order_id, *id);
                EXPECT_EQ(accepted->price, *price);
                EXPECT_EQ(accepted->direction, input.direction);
                EXPECT_EQ(accepted->original_quantity.get_quantity(), 10);
                EXPECT_EQ(rested->order_id, *id);
                EXPECT_EQ(rested->price, *price);
                EXPECT_EQ(rested->direction, input.direction);
                EXPECT_EQ(rested->remaining_quantity.get_quantity(), 10);
                EXPECT_EQ(events[0].input_seq, input_seq);
                EXPECT_EQ(events[1].input_seq, input_seq);
                EXPECT_EQ(events[0].event_seq, 2 * input_seq - 1);
                EXPECT_EQ(events[1].event_seq, 2 * input_seq);

                EXPECT_TRUE(book.contains(*id));
                auto remaining = book.remaining_quantity(*id);
                ASSERT_TRUE(remaining.has_value());
                EXPECT_EQ(remaining->get_quantity(), 10);

                ++input_seq;
        }

        auto best_bid = book.best_bid();
        auto best_ask = book.best_ask();
        ASSERT_TRUE(best_bid.has_value());
        ASSERT_TRUE(best_ask.has_value());
        EXPECT_EQ(best_bid->get_price(), 1002);
        EXPECT_EQ(best_ask->get_price(), 1008);
        EXPECT_TRUE(*best_bid < *best_ask);
}

TEST(OrderBookTest, RejectZeroQuantityWithoutChangingBook) {
        llme::OrderBook book;

        auto existing_id = llme::OrderId::create_id(1);
        auto rejected_id = llme::OrderId::create_id(42);
        auto existing_price = llme::Price::create_price(1000);
        auto rejected_price = llme::Price::create_price(1001);
        ASSERT_TRUE(existing_id.has_value());
        ASSERT_TRUE(rejected_id.has_value());
        ASSERT_TRUE(existing_price.has_value());
        ASSERT_TRUE(rejected_price.has_value());

        auto initial_events =
            book.add_limit(llme::AddLimitCommand{*existing_id, *existing_price, llme::Quantity{100},
                                                 llme::Order::Direction::BUY},
                           1);
        ASSERT_EQ(initial_events.size(), 2);
        ASSERT_TRUE(book.contains(*existing_id));

        auto events =
            book.add_limit(llme::AddLimitCommand{*rejected_id, *rejected_price, llme::Quantity{0},
                                                 llme::Order::Direction::BUY},
                           2);

        ASSERT_EQ(events.size(), 1);
        auto *rejected = std::get_if<llme::OrderRejected>(&events[0].payload);
        ASSERT_NE(rejected, nullptr);
        EXPECT_EQ(rejected->order_id, *rejected_id);
        EXPECT_EQ(rejected->failure, llme::Failure::ORDER_INVALID_QUANTITY);
        EXPECT_EQ(events[0].input_seq, 2);
        EXPECT_EQ(events[0].event_seq, 3);

        EXPECT_FALSE(book.contains(*rejected_id));
        EXPECT_FALSE(book.remaining_quantity(*rejected_id).has_value());
        EXPECT_TRUE(book.contains(*existing_id));

        auto remaining = book.remaining_quantity(*existing_id);
        ASSERT_TRUE(remaining.has_value());
        EXPECT_EQ(remaining->get_quantity(), 100);

        auto best_bid = book.best_bid();
        ASSERT_TRUE(best_bid.has_value());
        EXPECT_EQ(*best_bid, *existing_price);
        EXPECT_FALSE(book.best_ask().has_value());
}

TEST(OrderBookTest, RejectExcessiveQuantityBeforeMatching) {
        llme::OrderBook book;

        auto existing_id = llme::OrderId::create_id(1);
        auto rejected_id = llme::OrderId::create_id(42);
        auto bid_price = llme::Price::create_price(1000);
        auto sell_price = llme::Price::create_price(999);
        ASSERT_TRUE(existing_id.has_value());
        ASSERT_TRUE(rejected_id.has_value());
        ASSERT_TRUE(bid_price.has_value());
        ASSERT_TRUE(sell_price.has_value());

        auto initial_events =
            book.add_limit(llme::AddLimitCommand{*existing_id, *bid_price, llme::Quantity{100},
                                                 llme::Order::Direction::BUY},
                           1);
        ASSERT_EQ(initial_events.size(), 2);
        ASSERT_TRUE(book.contains(*existing_id));

        auto events =
            book.add_limit(llme::AddLimitCommand{*rejected_id, *sell_price, llme::Quantity{1000001},
                                                 llme::Order::Direction::SELL},
                           2);

        ASSERT_EQ(events.size(), 1);
        auto *rejected = std::get_if<llme::OrderRejected>(&events[0].payload);
        ASSERT_NE(rejected, nullptr);
        EXPECT_EQ(rejected->order_id, *rejected_id);
        EXPECT_EQ(rejected->failure, llme::Failure::ORDER_INVALID_QUANTITY);
        EXPECT_EQ(events[0].input_seq, 2);
        EXPECT_EQ(events[0].event_seq, 3);

        EXPECT_FALSE(book.contains(*rejected_id));
        EXPECT_FALSE(book.remaining_quantity(*rejected_id).has_value());
        EXPECT_TRUE(book.contains(*existing_id));

        auto remaining = book.remaining_quantity(*existing_id);
        ASSERT_TRUE(remaining.has_value());
        EXPECT_EQ(remaining->get_quantity(), 100);

        auto best_bid = book.best_bid();
        ASSERT_TRUE(best_bid.has_value());
        EXPECT_EQ(*best_bid, *bid_price);
        EXPECT_FALSE(book.best_ask().has_value());
}

TEST(OrderBookTest, AcceptMinimumOrderQuantity) {
        llme::OrderBook book;

        auto id = llme::OrderId::create_id(42);
        auto price = llme::Price::create_price(1025);
        ASSERT_TRUE(id.has_value());
        ASSERT_TRUE(price.has_value());

        auto events = book.add_limit(
            llme::AddLimitCommand{*id, *price, llme::Quantity{1}, llme::Order::Direction::BUY}, 1);

        ASSERT_EQ(events.size(), 2);
        auto *accepted = std::get_if<llme::OrderAccepted>(&events[0].payload);
        auto *rested = std::get_if<llme::OrderRested>(&events[1].payload);
        ASSERT_NE(accepted, nullptr);
        ASSERT_NE(rested, nullptr);

        EXPECT_EQ(events[0].input_seq, 1);
        EXPECT_EQ(events[1].input_seq, 1);
        EXPECT_EQ(events[0].event_seq, 1);
        EXPECT_EQ(events[1].event_seq, 2);

        EXPECT_EQ(accepted->order_id, *id);
        EXPECT_EQ(accepted->price, *price);
        EXPECT_EQ(accepted->direction, llme::Order::Direction::BUY);
        EXPECT_EQ(accepted->original_quantity.get_quantity(), 1);
        EXPECT_EQ(rested->order_id, *id);
        EXPECT_EQ(rested->price, *price);
        EXPECT_EQ(rested->direction, llme::Order::Direction::BUY);
        EXPECT_EQ(rested->remaining_quantity.get_quantity(), 1);

        EXPECT_TRUE(book.contains(*id));
        auto remaining = book.remaining_quantity(*id);
        ASSERT_TRUE(remaining.has_value());
        EXPECT_EQ(remaining->get_quantity(), 1);

        auto best_bid = book.best_bid();
        ASSERT_TRUE(best_bid.has_value());
        EXPECT_EQ(*best_bid, *price);
        EXPECT_FALSE(book.best_ask().has_value());
}

TEST(OrderBookTest, AcceptMaximumOrderQuantity) {
        llme::OrderBook book;

        auto id = llme::OrderId::create_id(42);
        auto price = llme::Price::create_price(1025);
        ASSERT_TRUE(id.has_value());
        ASSERT_TRUE(price.has_value());

        auto events = book.add_limit(llme::AddLimitCommand{*id, *price, llme::Quantity{1000000},
                                                           llme::Order::Direction::SELL},
                                     1);

        ASSERT_EQ(events.size(), 2);
        auto *accepted = std::get_if<llme::OrderAccepted>(&events[0].payload);
        auto *rested = std::get_if<llme::OrderRested>(&events[1].payload);
        ASSERT_NE(accepted, nullptr);
        ASSERT_NE(rested, nullptr);

        EXPECT_EQ(events[0].input_seq, 1);
        EXPECT_EQ(events[1].input_seq, 1);
        EXPECT_EQ(events[0].event_seq, 1);
        EXPECT_EQ(events[1].event_seq, 2);

        EXPECT_EQ(accepted->order_id, *id);
        EXPECT_EQ(accepted->price, *price);
        EXPECT_EQ(accepted->direction, llme::Order::Direction::SELL);
        EXPECT_EQ(accepted->original_quantity.get_quantity(), 1000000);
        EXPECT_EQ(rested->order_id, *id);
        EXPECT_EQ(rested->price, *price);
        EXPECT_EQ(rested->direction, llme::Order::Direction::SELL);
        EXPECT_EQ(rested->remaining_quantity.get_quantity(), 1000000);

        EXPECT_TRUE(book.contains(*id));
        auto remaining = book.remaining_quantity(*id);
        ASSERT_TRUE(remaining.has_value());
        EXPECT_EQ(remaining->get_quantity(), 1000000);

        auto best_ask = book.best_ask();
        ASSERT_TRUE(best_ask.has_value());
        EXPECT_EQ(*best_ask, *price);
        EXPECT_FALSE(book.best_bid().has_value());
}

TEST(OrderBookTest, RejectedAddDoesNotOccupyId) {
        llme::OrderBook book;

        auto id = llme::OrderId::create_id(42);
        auto price = llme::Price::create_price(1025);
        ASSERT_TRUE(id.has_value());
        ASSERT_TRUE(price.has_value());

        auto rejected_events = book.add_limit(
            llme::AddLimitCommand{*id, *price, llme::Quantity{0}, llme::Order::Direction::BUY}, 1);

        ASSERT_EQ(rejected_events.size(), 1);
        auto *rejected = std::get_if<llme::OrderRejected>(&rejected_events[0].payload);
        ASSERT_NE(rejected, nullptr);
        EXPECT_EQ(rejected->order_id, *id);
        EXPECT_EQ(rejected->failure, llme::Failure::ORDER_INVALID_QUANTITY);
        EXPECT_EQ(rejected_events[0].input_seq, 1);
        EXPECT_EQ(rejected_events[0].event_seq, 1);
        EXPECT_FALSE(book.contains(*id));
        EXPECT_FALSE(book.remaining_quantity(*id).has_value());
        EXPECT_FALSE(book.best_bid().has_value());
        EXPECT_FALSE(book.best_ask().has_value());

        auto events = book.add_limit(
            llme::AddLimitCommand{*id, *price, llme::Quantity{100}, llme::Order::Direction::BUY},
            2);

        ASSERT_EQ(events.size(), 2);
        auto *accepted = std::get_if<llme::OrderAccepted>(&events[0].payload);
        auto *rested = std::get_if<llme::OrderRested>(&events[1].payload);
        ASSERT_NE(accepted, nullptr);
        ASSERT_NE(rested, nullptr);

        EXPECT_EQ(events[0].input_seq, 2);
        EXPECT_EQ(events[1].input_seq, 2);
        EXPECT_EQ(events[0].event_seq, 2);
        EXPECT_EQ(events[1].event_seq, 3);
        EXPECT_EQ(accepted->order_id, *id);
        EXPECT_EQ(accepted->price, *price);
        EXPECT_EQ(accepted->direction, llme::Order::Direction::BUY);
        EXPECT_EQ(accepted->original_quantity.get_quantity(), 100);
        EXPECT_EQ(rested->order_id, *id);
        EXPECT_EQ(rested->price, *price);
        EXPECT_EQ(rested->direction, llme::Order::Direction::BUY);
        EXPECT_EQ(rested->remaining_quantity.get_quantity(), 100);

        EXPECT_TRUE(book.contains(*id));
        auto remaining = book.remaining_quantity(*id);
        ASSERT_TRUE(remaining.has_value());
        EXPECT_EQ(remaining->get_quantity(), 100);

        auto best_bid = book.best_bid();
        ASSERT_TRUE(best_bid.has_value());
        EXPECT_EQ(*best_bid, *price);
        EXPECT_FALSE(book.best_ask().has_value());
}

TEST(OrderBookTest, RejectActiveDuplicateIdAtSameLevel) {
        llme::OrderBook book;

        auto id = llme::OrderId::create_id(42);
        auto price = llme::Price::create_price(1025);
        ASSERT_TRUE(id.has_value());
        ASSERT_TRUE(price.has_value());

        auto initial_events = book.add_limit(
            llme::AddLimitCommand{*id, *price, llme::Quantity{100}, llme::Order::Direction::BUY},
            1);
        ASSERT_EQ(initial_events.size(), 2);
        ASSERT_TRUE(book.contains(*id));

        auto events = book.add_limit(
            llme::AddLimitCommand{*id, *price, llme::Quantity{50}, llme::Order::Direction::BUY}, 2);

        ASSERT_EQ(events.size(), 1);
        auto *rejected = std::get_if<llme::OrderRejected>(&events[0].payload);
        ASSERT_NE(rejected, nullptr);
        EXPECT_EQ(rejected->order_id, *id);
        EXPECT_EQ(rejected->failure, llme::Failure::ID_IN_HISTORY);
        EXPECT_EQ(events[0].input_seq, 2);
        EXPECT_EQ(events[0].event_seq, 3);

        EXPECT_TRUE(book.contains(*id));
        auto remaining = book.remaining_quantity(*id);
        ASSERT_TRUE(remaining.has_value());
        EXPECT_EQ(remaining->get_quantity(), 100);

        auto best_bid = book.best_bid();
        ASSERT_TRUE(best_bid.has_value());
        EXPECT_EQ(*best_bid, *price);
        EXPECT_FALSE(book.best_ask().has_value());

        auto canceled = book.cancel(*id);
        ASSERT_TRUE(canceled.has_value());
        EXPECT_EQ(canceled->get_quantity(), 100);
        EXPECT_FALSE(book.contains(*id));
        EXPECT_FALSE(book.remaining_quantity(*id).has_value());
        EXPECT_FALSE(book.best_bid().has_value());
        EXPECT_FALSE(book.best_ask().has_value());
}

TEST(OrderBookTest, RejectActiveDuplicateIdAcrossPriceLevels) {
        llme::OrderBook book;

        auto id = llme::OrderId::create_id(42);
        auto original_price = llme::Price::create_price(1000);
        auto duplicate_price = llme::Price::create_price(1001);
        ASSERT_TRUE(id.has_value());
        ASSERT_TRUE(original_price.has_value());
        ASSERT_TRUE(duplicate_price.has_value());

        auto initial_events =
            book.add_limit(llme::AddLimitCommand{*id, *original_price, llme::Quantity{100},
                                                 llme::Order::Direction::BUY},
                           1);
        ASSERT_EQ(initial_events.size(), 2);
        ASSERT_TRUE(book.contains(*id));

        auto events =
            book.add_limit(llme::AddLimitCommand{*id, *duplicate_price, llme::Quantity{50},
                                                 llme::Order::Direction::BUY},
                           2);

        ASSERT_EQ(events.size(), 1);
        auto *rejected = std::get_if<llme::OrderRejected>(&events[0].payload);
        ASSERT_NE(rejected, nullptr);
        EXPECT_EQ(rejected->order_id, *id);
        EXPECT_EQ(rejected->failure, llme::Failure::ID_IN_HISTORY);
        EXPECT_EQ(events[0].input_seq, 2);
        EXPECT_EQ(events[0].event_seq, 3);

        EXPECT_TRUE(book.contains(*id));
        auto remaining = book.remaining_quantity(*id);
        ASSERT_TRUE(remaining.has_value());
        EXPECT_EQ(remaining->get_quantity(), 100);

        auto best_bid = book.best_bid();
        ASSERT_TRUE(best_bid.has_value());
        EXPECT_EQ(*best_bid, *original_price);
        EXPECT_FALSE(book.best_ask().has_value());

        auto canceled = book.cancel(*id);
        ASSERT_TRUE(canceled.has_value());
        EXPECT_EQ(canceled->get_quantity(), 100);
        EXPECT_FALSE(book.contains(*id));
        EXPECT_FALSE(book.remaining_quantity(*id).has_value());
        EXPECT_FALSE(book.best_bid().has_value());
        EXPECT_FALSE(book.best_ask().has_value());
}

TEST(OrderBookTest, RejectActiveDuplicateIdAcrossDirectionsBeforeMatching) {
        llme::OrderBook book;

        auto id = llme::OrderId::create_id(42);
        auto bid_price = llme::Price::create_price(1000);
        auto sell_price = llme::Price::create_price(999);
        ASSERT_TRUE(id.has_value());
        ASSERT_TRUE(bid_price.has_value());
        ASSERT_TRUE(sell_price.has_value());

        auto initial_events =
            book.add_limit(llme::AddLimitCommand{*id, *bid_price, llme::Quantity{100},
                                                 llme::Order::Direction::BUY},
                           1);
        ASSERT_EQ(initial_events.size(), 2);
        ASSERT_TRUE(book.contains(*id));

        auto events = book.add_limit(llme::AddLimitCommand{*id, *sell_price, llme::Quantity{50},
                                                           llme::Order::Direction::SELL},
                                     2);

        ASSERT_EQ(events.size(), 1);
        auto *rejected = std::get_if<llme::OrderRejected>(&events[0].payload);
        ASSERT_NE(rejected, nullptr);
        EXPECT_EQ(rejected->order_id, *id);
        EXPECT_EQ(rejected->failure, llme::Failure::ID_IN_HISTORY);
        EXPECT_EQ(events[0].input_seq, 2);
        EXPECT_EQ(events[0].event_seq, 3);

        EXPECT_TRUE(book.contains(*id));
        auto remaining = book.remaining_quantity(*id);
        ASSERT_TRUE(remaining.has_value());
        EXPECT_EQ(remaining->get_quantity(), 100);

        auto best_bid = book.best_bid();
        ASSERT_TRUE(best_bid.has_value());
        EXPECT_EQ(*best_bid, *bid_price);
        EXPECT_FALSE(book.best_ask().has_value());

        auto canceled = book.cancel(*id);
        ASSERT_TRUE(canceled.has_value());
        EXPECT_EQ(canceled->get_quantity(), 100);
        EXPECT_FALSE(book.contains(*id));
        EXPECT_FALSE(book.remaining_quantity(*id).has_value());
        EXPECT_FALSE(book.best_bid().has_value());
        EXPECT_FALSE(book.best_ask().has_value());
}

TEST(OrderBookTest, RejectIdReuseAfterCancellation) {
        llme::OrderBook book;

        auto id = llme::OrderId::create_id(42);
        auto price = llme::Price::create_price(1025);
        ASSERT_TRUE(id.has_value());
        ASSERT_TRUE(price.has_value());

        auto initial_events = book.add_limit(
            llme::AddLimitCommand{*id, *price, llme::Quantity{100}, llme::Order::Direction::BUY},
            1);
        ASSERT_EQ(initial_events.size(), 2);
        ASSERT_TRUE(book.contains(*id));

        auto canceled = book.cancel(*id);
        ASSERT_TRUE(canceled.has_value());
        EXPECT_EQ(canceled->get_quantity(), 100);
        ASSERT_FALSE(book.contains(*id));
        ASSERT_FALSE(book.remaining_quantity(*id).has_value());
        ASSERT_FALSE(book.best_bid().has_value());
        ASSERT_FALSE(book.best_ask().has_value());

        auto events = book.add_limit(
            llme::AddLimitCommand{*id, *price, llme::Quantity{50}, llme::Order::Direction::BUY}, 2);

        ASSERT_EQ(events.size(), 1);
        auto *rejected = std::get_if<llme::OrderRejected>(&events[0].payload);
        ASSERT_NE(rejected, nullptr);
        EXPECT_EQ(rejected->order_id, *id);
        EXPECT_EQ(rejected->failure, llme::Failure::ID_IN_HISTORY);
        EXPECT_EQ(events[0].input_seq, 2);

        EXPECT_EQ(events[0].event_seq, 3);

        EXPECT_FALSE(book.contains(*id));
        EXPECT_FALSE(book.remaining_quantity(*id).has_value());
        EXPECT_FALSE(book.best_bid().has_value());
        EXPECT_FALSE(book.best_ask().has_value());
}

TEST(OrderBookTest, RejectBothIdsAfterFullExecution) {
        llme::OrderBook book;

        auto resting_id = llme::OrderId::create_id(90);
        auto aggressor_id = llme::OrderId::create_id(10);
        auto price = llme::Price::create_price(1000);
        ASSERT_TRUE(resting_id.has_value());
        ASSERT_TRUE(aggressor_id.has_value());
        ASSERT_TRUE(price.has_value());

        auto resting_events =
            book.add_limit(llme::AddLimitCommand{*resting_id, *price, llme::Quantity{100},
                                                 llme::Order::Direction::SELL},
                           1);
        ASSERT_EQ(resting_events.size(), 2);
        ASSERT_TRUE(book.contains(*resting_id));

        auto events =
            book.add_limit(llme::AddLimitCommand{*aggressor_id, *price, llme::Quantity{100},
                                                 llme::Order::Direction::BUY},
                           2);

        ASSERT_EQ(events.size(), 2);
        auto *accepted = std::get_if<llme::OrderAccepted>(&events[0].payload);
        auto *trade = std::get_if<llme::TradeExecuted>(&events[1].payload);
        ASSERT_NE(accepted, nullptr);
        ASSERT_NE(trade, nullptr);

        EXPECT_EQ(accepted->order_id, *aggressor_id);
        EXPECT_EQ(accepted->direction, llme::Order::Direction::BUY);
        EXPECT_EQ(accepted->price, *price);
        EXPECT_EQ(accepted->original_quantity.get_quantity(), 100);
        EXPECT_EQ(trade->aggressor_id, *aggressor_id);
        EXPECT_EQ(trade->resting_id, *resting_id);
        EXPECT_EQ(trade->price, *price);
        EXPECT_EQ(trade->deal_quantity.get_quantity(), 100);
        EXPECT_EQ(trade->aggressor_direction, llme::Order::Direction::BUY);
        EXPECT_EQ(events[0].input_seq, 2);
        EXPECT_EQ(events[1].input_seq, 2);
        EXPECT_EQ(events[0].event_seq, 3);
        EXPECT_EQ(events[1].event_seq, 4);

        ASSERT_FALSE(book.contains(*resting_id));
        ASSERT_FALSE(book.contains(*aggressor_id));
        ASSERT_FALSE(book.remaining_quantity(*resting_id).has_value());
        ASSERT_FALSE(book.remaining_quantity(*aggressor_id).has_value());
        ASSERT_FALSE(book.best_bid().has_value());
        ASSERT_FALSE(book.best_ask().has_value());

        const llme::OrderId ended_ids[] = {*resting_id, *aggressor_id};
        std::uint64_t input_seq = 3;
        for (const auto &ended_id : ended_ids) {
                auto rejected_events =
                    book.add_limit(llme::AddLimitCommand{ended_id, *price, llme::Quantity{1},
                                                         llme::Order::Direction::BUY},
                                   input_seq);

                ASSERT_EQ(rejected_events.size(), 1);
                auto *rejected = std::get_if<llme::OrderRejected>(&rejected_events[0].payload);
                ASSERT_NE(rejected, nullptr);
                EXPECT_EQ(rejected->order_id, ended_id);
                EXPECT_EQ(rejected->failure, llme::Failure::ID_IN_HISTORY);
                EXPECT_EQ(rejected_events[0].input_seq, input_seq);
                EXPECT_EQ(rejected_events[0].event_seq, input_seq + 2);

                EXPECT_FALSE(book.contains(ended_id));
                EXPECT_FALSE(book.remaining_quantity(ended_id).has_value());
                EXPECT_FALSE(book.best_bid().has_value());
                EXPECT_FALSE(book.best_ask().has_value());

                ++input_seq;
        }
}

TEST(OrderBookTest, BuyMatchesAtExactLimit) {
        llme::OrderBook book;

        auto resting_id = llme::OrderId::create_id(90);
        auto aggressor_id = llme::OrderId::create_id(10);
        auto price = llme::Price::create_price(1000);
        ASSERT_TRUE(resting_id.has_value());
        ASSERT_TRUE(aggressor_id.has_value());
        ASSERT_TRUE(price.has_value());

        auto initial_events =
            book.add_limit(llme::AddLimitCommand{*resting_id, *price, llme::Quantity{100},
                                                 llme::Order::Direction::SELL},
                           1);
        ASSERT_EQ(initial_events.size(), 2);

        auto events =
            book.add_limit(llme::AddLimitCommand{*aggressor_id, *price, llme::Quantity{40},
                                                 llme::Order::Direction::BUY},
                           2);

        ASSERT_EQ(events.size(), 2);
        auto *accepted = std::get_if<llme::OrderAccepted>(&events[0].payload);
        auto *trade = std::get_if<llme::TradeExecuted>(&events[1].payload);
        ASSERT_NE(accepted, nullptr);
        ASSERT_NE(trade, nullptr);

        EXPECT_EQ(accepted->order_id, *aggressor_id);
        EXPECT_EQ(accepted->direction, llme::Order::Direction::BUY);
        EXPECT_EQ(accepted->price, *price);
        EXPECT_EQ(accepted->original_quantity.get_quantity(), 40);
        EXPECT_EQ(trade->aggressor_id, *aggressor_id);
        EXPECT_EQ(trade->resting_id, *resting_id);
        EXPECT_EQ(trade->price, *price);
        EXPECT_EQ(trade->deal_quantity.get_quantity(), 40);
        EXPECT_EQ(trade->aggressor_direction, llme::Order::Direction::BUY);
        EXPECT_EQ(events[0].input_seq, 2);
        EXPECT_EQ(events[1].input_seq, 2);
        EXPECT_EQ(events[0].event_seq, 3);
        EXPECT_EQ(events[1].event_seq, 4);

        EXPECT_FALSE(book.contains(*aggressor_id));
        EXPECT_FALSE(book.remaining_quantity(*aggressor_id).has_value());
        EXPECT_TRUE(book.contains(*resting_id));
        auto remaining = book.remaining_quantity(*resting_id);
        ASSERT_TRUE(remaining.has_value());
        EXPECT_EQ(remaining->get_quantity(), 60);
        EXPECT_EQ(trade->deal_quantity.get_quantity() + remaining->get_quantity(), 100);

        EXPECT_FALSE(book.best_bid().has_value());
        auto best_ask = book.best_ask();
        ASSERT_TRUE(best_ask.has_value());
        EXPECT_EQ(*best_ask, *price);
}


TEST(OrderBookTest, SellMatchesAtExactLimitAndRestsRemaining) {
        llme::OrderBook book;

        auto resting_id = llme::OrderId::create_id(90);
        auto aggressor_id = llme::OrderId::create_id(10);
        auto price = llme::Price::create_price(1000);
        ASSERT_TRUE(resting_id.has_value());
        ASSERT_TRUE(aggressor_id.has_value());
        ASSERT_TRUE(price.has_value());

        auto initial_events =
            book.add_limit(llme::AddLimitCommand{*resting_id, *price, llme::Quantity{40},
                                                 llme::Order::Direction::BUY},
                           1);
        ASSERT_EQ(initial_events.size(), 2);

        auto events =
            book.add_limit(llme::AddLimitCommand{*aggressor_id, *price, llme::Quantity{100},
                                                 llme::Order::Direction::SELL},
                           2);

        ASSERT_EQ(events.size(), 3);
        auto *accepted = std::get_if<llme::OrderAccepted>(&events[0].payload);
        auto *trade = std::get_if<llme::TradeExecuted>(&events[1].payload);
        auto *rested = std::get_if<llme::OrderRested>(&events[2].payload);
        ASSERT_NE(accepted, nullptr);
        ASSERT_NE(trade, nullptr);
        ASSERT_NE(rested, nullptr);

        EXPECT_EQ(accepted->order_id, *aggressor_id);
        EXPECT_EQ(accepted->direction, llme::Order::Direction::SELL);
        EXPECT_EQ(accepted->price, *price);
        EXPECT_EQ(accepted->original_quantity.get_quantity(), 100);
        EXPECT_EQ(trade->aggressor_id, *aggressor_id);
        EXPECT_EQ(trade->resting_id, *resting_id);
        EXPECT_EQ(trade->price, *price);
        EXPECT_EQ(trade->deal_quantity.get_quantity(), 40);
        EXPECT_EQ(trade->aggressor_direction, llme::Order::Direction::SELL);
        EXPECT_EQ(rested->order_id, *aggressor_id);
        EXPECT_EQ(rested->direction, llme::Order::Direction::SELL);
        EXPECT_EQ(rested->price, *price);
        EXPECT_EQ(rested->remaining_quantity.get_quantity(), 60);

        for (std::size_t i = 0; i < events.size(); ++i) {
                EXPECT_EQ(events[i].input_seq, 2);
                EXPECT_EQ(events[i].event_seq, 3 + i);
        }

        EXPECT_FALSE(book.contains(*resting_id));
        EXPECT_FALSE(book.remaining_quantity(*resting_id).has_value());
        EXPECT_TRUE(book.contains(*aggressor_id));
        auto remaining = book.remaining_quantity(*aggressor_id);
        ASSERT_TRUE(remaining.has_value());
        EXPECT_EQ(remaining->get_quantity(), 60);
        EXPECT_EQ(trade->deal_quantity.get_quantity() + remaining->get_quantity(), 100);

        EXPECT_FALSE(book.best_bid().has_value());
        auto best_ask = book.best_ask();
        ASSERT_TRUE(best_ask.has_value());
        EXPECT_EQ(*best_ask, *price);
}

TEST(OrderBookTest, BuyOneTickBelowAskDoesNotTrade) {
        llme::OrderBook book;

        auto resting_id = llme::OrderId::create_id(90);
        auto aggressor_id = llme::OrderId::create_id(10);
        auto ask_price = llme::Price::create_price(1001);
        auto buy_limit = llme::Price::create_price(1000);
        ASSERT_TRUE(resting_id.has_value());
        ASSERT_TRUE(aggressor_id.has_value());
        ASSERT_TRUE(ask_price.has_value());
        ASSERT_TRUE(buy_limit.has_value());

        auto initial_events =
            book.add_limit(llme::AddLimitCommand{*resting_id, *ask_price, llme::Quantity{100},
                                                 llme::Order::Direction::SELL},
                           1);
        ASSERT_EQ(initial_events.size(), 2);

        auto events =
            book.add_limit(llme::AddLimitCommand{*aggressor_id, *buy_limit, llme::Quantity{40},
                                                 llme::Order::Direction::BUY},
                           2);

        ASSERT_EQ(events.size(), 2);
        auto *accepted = std::get_if<llme::OrderAccepted>(&events[0].payload);
        auto *rested = std::get_if<llme::OrderRested>(&events[1].payload);
        ASSERT_NE(accepted, nullptr);
        ASSERT_NE(rested, nullptr);

        EXPECT_EQ(accepted->order_id, *aggressor_id);
        EXPECT_EQ(accepted->direction, llme::Order::Direction::BUY);
        EXPECT_EQ(accepted->price, *buy_limit);
        EXPECT_EQ(accepted->original_quantity.get_quantity(), 40);
        EXPECT_EQ(rested->order_id, *aggressor_id);
        EXPECT_EQ(rested->direction, llme::Order::Direction::BUY);
        EXPECT_EQ(rested->price, *buy_limit);
        EXPECT_EQ(rested->remaining_quantity.get_quantity(), 40);
        EXPECT_EQ(events[0].input_seq, 2);
        EXPECT_EQ(events[1].input_seq, 2);
        EXPECT_EQ(events[0].event_seq, 3);
        EXPECT_EQ(events[1].event_seq, 4);

        EXPECT_TRUE(book.contains(*resting_id));
        EXPECT_TRUE(book.contains(*aggressor_id));
        auto resting_remaining = book.remaining_quantity(*resting_id);
        auto aggressor_remaining = book.remaining_quantity(*aggressor_id);
        ASSERT_TRUE(resting_remaining.has_value());
        ASSERT_TRUE(aggressor_remaining.has_value());
        EXPECT_EQ(resting_remaining->get_quantity(), 100);
        EXPECT_EQ(aggressor_remaining->get_quantity(), 40);

        auto best_bid = book.best_bid();
        auto best_ask = book.best_ask();
        ASSERT_TRUE(best_bid.has_value());
        ASSERT_TRUE(best_ask.has_value());
        EXPECT_EQ(*best_bid, *buy_limit);
        EXPECT_EQ(*best_ask, *ask_price);
        EXPECT_TRUE(*best_bid < *best_ask);
}

TEST(OrderBookTest, SellOneTickAboveBidDoesNotTrade) {
        llme::OrderBook book;

        auto resting_id = llme::OrderId::create_id(90);
        auto aggressor_id = llme::OrderId::create_id(10);
        auto bid_price = llme::Price::create_price(1000);
        auto sell_limit = llme::Price::create_price(1001);
        ASSERT_TRUE(resting_id.has_value());
        ASSERT_TRUE(aggressor_id.has_value());
        ASSERT_TRUE(bid_price.has_value());
        ASSERT_TRUE(sell_limit.has_value());

        auto initial_events =
            book.add_limit(llme::AddLimitCommand{*resting_id, *bid_price, llme::Quantity{100},
                                                 llme::Order::Direction::BUY},
                           1);
        ASSERT_EQ(initial_events.size(), 2);

        auto events =
            book.add_limit(llme::AddLimitCommand{*aggressor_id, *sell_limit, llme::Quantity{40},
                                                 llme::Order::Direction::SELL},
                           2);

        ASSERT_EQ(events.size(), 2);
        auto *accepted = std::get_if<llme::OrderAccepted>(&events[0].payload);
        auto *rested = std::get_if<llme::OrderRested>(&events[1].payload);
        ASSERT_NE(accepted, nullptr);
        ASSERT_NE(rested, nullptr);

        EXPECT_EQ(accepted->order_id, *aggressor_id);
        EXPECT_EQ(accepted->direction, llme::Order::Direction::SELL);
        EXPECT_EQ(accepted->price, *sell_limit);
        EXPECT_EQ(accepted->original_quantity.get_quantity(), 40);
        EXPECT_EQ(rested->order_id, *aggressor_id);
        EXPECT_EQ(rested->direction, llme::Order::Direction::SELL);
        EXPECT_EQ(rested->price, *sell_limit);
        EXPECT_EQ(rested->remaining_quantity.get_quantity(), 40);
        EXPECT_EQ(events[0].input_seq, 2);
        EXPECT_EQ(events[1].input_seq, 2);
        EXPECT_EQ(events[0].event_seq, 3);
        EXPECT_EQ(events[1].event_seq, 4);

        EXPECT_TRUE(book.contains(*resting_id));
        EXPECT_TRUE(book.contains(*aggressor_id));
        auto resting_remaining = book.remaining_quantity(*resting_id);
        auto aggressor_remaining = book.remaining_quantity(*aggressor_id);
        ASSERT_TRUE(resting_remaining.has_value());
        ASSERT_TRUE(aggressor_remaining.has_value());
        EXPECT_EQ(resting_remaining->get_quantity(), 100);
        EXPECT_EQ(aggressor_remaining->get_quantity(), 40);

        auto best_bid = book.best_bid();
        auto best_ask = book.best_ask();
        ASSERT_TRUE(best_bid.has_value());
        ASSERT_TRUE(best_ask.has_value());
        EXPECT_EQ(*best_bid, *bid_price);
        EXPECT_EQ(*best_ask, *sell_limit);
        EXPECT_TRUE(*best_bid < *best_ask);
}


TEST(OrderBookTest, BuyTradesAtRestingAskPrice) {
    llme::OrderBook book;
    auto maker_id = llme::OrderId::create_id(90);
    auto taker_id = llme::OrderId::create_id(10);
    auto ask_price = llme::Price::create_price(1000);
    auto buy_limit = llme::Price::create_price(1010);
    ASSERT_TRUE(maker_id.has_value());
    ASSERT_TRUE(taker_id.has_value());
    ASSERT_TRUE(ask_price.has_value());
    ASSERT_TRUE(buy_limit.has_value());

    auto initial = book.add_limit(
        {*maker_id, *ask_price, llme::Quantity{100},
         llme::Order::Direction::SELL}, 1);
    ASSERT_EQ(initial.size(), 2);

    auto events = book.add_limit(
        {*taker_id, *buy_limit, llme::Quantity{100},
         llme::Order::Direction::BUY}, 2);

    ASSERT_EQ(events.size(), 2);
    auto* accepted = std::get_if<llme::OrderAccepted>(&events[0].payload);
    auto* trade = std::get_if<llme::TradeExecuted>(&events[1].payload);
    ASSERT_NE(accepted, nullptr);
    ASSERT_NE(trade, nullptr);

    EXPECT_EQ(accepted->order_id, *taker_id);
    EXPECT_EQ(accepted->price, *buy_limit);
    EXPECT_EQ(accepted->direction, llme::Order::Direction::BUY);
    EXPECT_EQ(accepted->original_quantity.get_quantity(), 100);

    EXPECT_EQ(trade->aggressor_id, *taker_id);
    EXPECT_EQ(trade->resting_id, *maker_id);
    EXPECT_EQ(trade->price, *ask_price);
    EXPECT_EQ(trade->deal_quantity.get_quantity(), 100);
    EXPECT_EQ(trade->aggressor_direction, llme::Order::Direction::BUY);
    EXPECT_EQ(events[0].input_seq, 2);
    EXPECT_EQ(events[1].input_seq, 2);
    EXPECT_EQ(events[0].event_seq, 3);
    EXPECT_EQ(events[1].event_seq, 4);

    EXPECT_FALSE(book.contains(*maker_id));
    EXPECT_FALSE(book.contains(*taker_id));
    EXPECT_FALSE(book.remaining_quantity(*maker_id).has_value());
    EXPECT_FALSE(book.remaining_quantity(*taker_id).has_value());
    EXPECT_FALSE(book.best_bid().has_value());
    EXPECT_FALSE(book.best_ask().has_value());
}

TEST(OrderBookTest, SellTradesAtRestingBidPrice) {
    llme::OrderBook book;
    auto maker_id = llme::OrderId::create_id(90);
    auto taker_id = llme::OrderId::create_id(10);
    auto bid_price = llme::Price::create_price(1000);
    auto sell_limit = llme::Price::create_price(990);
    ASSERT_TRUE(maker_id.has_value());
    ASSERT_TRUE(taker_id.has_value());
    ASSERT_TRUE(bid_price.has_value());
    ASSERT_TRUE(sell_limit.has_value());

    auto initial = book.add_limit(
        {*maker_id, *bid_price, llme::Quantity{100},
         llme::Order::Direction::BUY}, 1);
    ASSERT_EQ(initial.size(), 2);

    auto events = book.add_limit(
        {*taker_id, *sell_limit, llme::Quantity{100},
         llme::Order::Direction::SELL}, 2);

    ASSERT_EQ(events.size(), 2);
    auto* accepted = std::get_if<llme::OrderAccepted>(&events[0].payload);
    auto* trade = std::get_if<llme::TradeExecuted>(&events[1].payload);
    ASSERT_NE(accepted, nullptr);
    ASSERT_NE(trade, nullptr);

    EXPECT_EQ(accepted->order_id, *taker_id);
    EXPECT_EQ(accepted->price, *sell_limit);
    EXPECT_EQ(accepted->direction, llme::Order::Direction::SELL);
    EXPECT_EQ(accepted->original_quantity.get_quantity(), 100);

    EXPECT_EQ(trade->aggressor_id, *taker_id);
    EXPECT_EQ(trade->resting_id, *maker_id);
    EXPECT_EQ(trade->price, *bid_price);
    EXPECT_EQ(trade->deal_quantity.get_quantity(), 100);
    EXPECT_EQ(trade->aggressor_direction, llme::Order::Direction::SELL);
    EXPECT_EQ(events[0].input_seq, 2);
    EXPECT_EQ(events[1].input_seq, 2);
    EXPECT_EQ(events[0].event_seq, 3);
    EXPECT_EQ(events[1].event_seq, 4);

    EXPECT_FALSE(book.contains(*maker_id));
    EXPECT_FALSE(book.contains(*taker_id));
    EXPECT_FALSE(book.remaining_quantity(*maker_id).has_value());
    EXPECT_FALSE(book.remaining_quantity(*taker_id).has_value());
    EXPECT_FALSE(book.best_bid().has_value());
    EXPECT_FALSE(book.best_ask().has_value());
}

TEST(OrderBookTest, BuyPreservesAskFifoAfterPartialFill) {
    llme::OrderBook book;
    auto id_a = llme::OrderId::create_id(90);
    auto id_b = llme::OrderId::create_id(10);
    auto id_c = llme::OrderId::create_id(20);
    auto id_d = llme::OrderId::create_id(30);
    auto price = llme::Price::create_price(1000);
    ASSERT_TRUE(id_a.has_value());
    ASSERT_TRUE(id_b.has_value());
    ASSERT_TRUE(id_c.has_value());
    ASSERT_TRUE(id_d.has_value());
    ASSERT_TRUE(price.has_value());

    auto added_a = book.add_limit(
        {*id_a, *price, llme::Quantity{100}, llme::Order::Direction::SELL}, 1);
    auto added_b = book.add_limit(
        {*id_b, *price, llme::Quantity{50}, llme::Order::Direction::SELL}, 2);
    ASSERT_EQ(added_a.size(), 2);
    ASSERT_EQ(added_b.size(), 2);

    auto first = book.add_limit(
        {*id_c, *price, llme::Quantity{40}, llme::Order::Direction::BUY}, 3);
    ASSERT_EQ(first.size(), 2);
    ASSERT_TRUE(std::holds_alternative<llme::OrderAccepted>(first[0].payload));
    auto* first_trade = std::get_if<llme::TradeExecuted>(&first[1].payload);
    ASSERT_NE(first_trade, nullptr);
    EXPECT_EQ(first_trade->aggressor_id, *id_c);
    EXPECT_EQ(first_trade->resting_id, *id_a);
    EXPECT_EQ(first_trade->price, *price);
    EXPECT_EQ(first_trade->deal_quantity.get_quantity(), 40);
    EXPECT_EQ(first_trade->aggressor_direction, llme::Order::Direction::BUY);
    EXPECT_EQ(first[0].input_seq, 3);
    EXPECT_EQ(first[1].input_seq, 3);
    EXPECT_EQ(first[0].event_seq, 5);
    EXPECT_EQ(first[1].event_seq, 6);

    auto a_remaining = book.remaining_quantity(*id_a);
    auto b_remaining = book.remaining_quantity(*id_b);
    ASSERT_TRUE(a_remaining.has_value());
    ASSERT_TRUE(b_remaining.has_value());
    EXPECT_EQ(a_remaining->get_quantity(), 60);
    EXPECT_EQ(b_remaining->get_quantity(), 50);
    EXPECT_FALSE(book.contains(*id_c));

    auto second = book.add_limit(
        {*id_d, *price, llme::Quantity{80}, llme::Order::Direction::BUY}, 4);
    ASSERT_EQ(second.size(), 3);
    ASSERT_TRUE(std::holds_alternative<llme::OrderAccepted>(second[0].payload));
    auto* trade_a = std::get_if<llme::TradeExecuted>(&second[1].payload);
    auto* trade_b = std::get_if<llme::TradeExecuted>(&second[2].payload);
    ASSERT_NE(trade_a, nullptr);
    ASSERT_NE(trade_b, nullptr);

    EXPECT_EQ(trade_a->aggressor_id, *id_d);
    EXPECT_EQ(trade_a->resting_id, *id_a);
    EXPECT_EQ(trade_a->deal_quantity.get_quantity(), 60);
    EXPECT_EQ(trade_a->price, *price);
    EXPECT_EQ(trade_a->aggressor_direction, llme::Order::Direction::BUY);
    EXPECT_EQ(trade_b->aggressor_id, *id_d);
    EXPECT_EQ(trade_b->resting_id, *id_b);
    EXPECT_EQ(trade_b->deal_quantity.get_quantity(), 20);
    EXPECT_EQ(trade_b->price, *price);
    EXPECT_EQ(trade_b->aggressor_direction, llme::Order::Direction::BUY);
    EXPECT_EQ(trade_a->deal_quantity.get_quantity() +
                  trade_b->deal_quantity.get_quantity(), 80);

    for (std::size_t i = 0; i < second.size(); ++i) {
        EXPECT_EQ(second[i].input_seq, 4);
        EXPECT_EQ(second[i].event_seq, 7 + i);
    }

    EXPECT_FALSE(book.contains(*id_a));
    EXPECT_FALSE(book.remaining_quantity(*id_a).has_value());
    EXPECT_FALSE(book.contains(*id_c));
    EXPECT_FALSE(book.contains(*id_d));
    EXPECT_FALSE(book.remaining_quantity(*id_d).has_value());
    EXPECT_TRUE(book.contains(*id_b));
    b_remaining = book.remaining_quantity(*id_b);
    ASSERT_TRUE(b_remaining.has_value());
    EXPECT_EQ(b_remaining->get_quantity(), 30);

    EXPECT_FALSE(book.best_bid().has_value());
    auto best_ask = book.best_ask();
    ASSERT_TRUE(best_ask.has_value());
    EXPECT_EQ(*best_ask, *price);

    auto canceled = book.cancel(*id_b);
    ASSERT_TRUE(canceled.has_value());
    EXPECT_EQ(canceled->get_quantity(), 30);
    EXPECT_FALSE(book.best_ask().has_value());
    EXPECT_FALSE(book.contains(*id_b));
}

TEST(OrderBookTest, SellPreservesBidFifoAfterPartialFill) {
    llme::OrderBook book;
    auto id_a = llme::OrderId::create_id(90);
    auto id_b = llme::OrderId::create_id(10);
    auto id_c = llme::OrderId::create_id(20);
    auto id_d = llme::OrderId::create_id(30);
    auto price = llme::Price::create_price(1000);
    ASSERT_TRUE(id_a.has_value());
    ASSERT_TRUE(id_b.has_value());
    ASSERT_TRUE(id_c.has_value());
    ASSERT_TRUE(id_d.has_value());
    ASSERT_TRUE(price.has_value());

    auto added_a = book.add_limit(
        {*id_a, *price, llme::Quantity{100}, llme::Order::Direction::BUY}, 1);
    auto added_b = book.add_limit(
        {*id_b, *price, llme::Quantity{50}, llme::Order::Direction::BUY}, 2);
    ASSERT_EQ(added_a.size(), 2);
    ASSERT_EQ(added_b.size(), 2);

    auto first = book.add_limit(
        {*id_c, *price, llme::Quantity{40}, llme::Order::Direction::SELL}, 3);
    ASSERT_EQ(first.size(), 2);
    ASSERT_TRUE(std::holds_alternative<llme::OrderAccepted>(first[0].payload));
    auto* first_trade = std::get_if<llme::TradeExecuted>(&first[1].payload);
    ASSERT_NE(first_trade, nullptr);
    EXPECT_EQ(first_trade->aggressor_id, *id_c);
    EXPECT_EQ(first_trade->resting_id, *id_a);
    EXPECT_EQ(first_trade->price, *price);
    EXPECT_EQ(first_trade->deal_quantity.get_quantity(), 40);
    EXPECT_EQ(first_trade->aggressor_direction, llme::Order::Direction::SELL);
    EXPECT_EQ(first[0].input_seq, 3);
    EXPECT_EQ(first[1].input_seq, 3);
    EXPECT_EQ(first[0].event_seq, 5);
    EXPECT_EQ(first[1].event_seq, 6);

    auto a_remaining = book.remaining_quantity(*id_a);
    auto b_remaining = book.remaining_quantity(*id_b);
    ASSERT_TRUE(a_remaining.has_value());
    ASSERT_TRUE(b_remaining.has_value());
    EXPECT_EQ(a_remaining->get_quantity(), 60);
    EXPECT_EQ(b_remaining->get_quantity(), 50);
    EXPECT_FALSE(book.contains(*id_c));

    auto second = book.add_limit(
        {*id_d, *price, llme::Quantity{80}, llme::Order::Direction::SELL}, 4);
    ASSERT_EQ(second.size(), 3);
    ASSERT_TRUE(std::holds_alternative<llme::OrderAccepted>(second[0].payload));
    auto* trade_a = std::get_if<llme::TradeExecuted>(&second[1].payload);
    auto* trade_b = std::get_if<llme::TradeExecuted>(&second[2].payload);
    ASSERT_NE(trade_a, nullptr);
    ASSERT_NE(trade_b, nullptr);

    EXPECT_EQ(trade_a->aggressor_id, *id_d);
    EXPECT_EQ(trade_a->resting_id, *id_a);
    EXPECT_EQ(trade_a->deal_quantity.get_quantity(), 60);
    EXPECT_EQ(trade_a->price, *price);
    EXPECT_EQ(trade_a->aggressor_direction, llme::Order::Direction::SELL);
    EXPECT_EQ(trade_b->aggressor_id, *id_d);
    EXPECT_EQ(trade_b->resting_id, *id_b);
    EXPECT_EQ(trade_b->deal_quantity.get_quantity(), 20);
    EXPECT_EQ(trade_b->price, *price);
    EXPECT_EQ(trade_b->aggressor_direction, llme::Order::Direction::SELL);
    EXPECT_EQ(trade_a->deal_quantity.get_quantity() +
                  trade_b->deal_quantity.get_quantity(), 80);

    for (std::size_t i = 0; i < second.size(); ++i) {
        EXPECT_EQ(second[i].input_seq, 4);
        EXPECT_EQ(second[i].event_seq, 7 + i);
    }

    EXPECT_FALSE(book.contains(*id_a));
    EXPECT_FALSE(book.remaining_quantity(*id_a).has_value());
    EXPECT_FALSE(book.contains(*id_c));
    EXPECT_FALSE(book.contains(*id_d));
    EXPECT_FALSE(book.remaining_quantity(*id_d).has_value());
    EXPECT_TRUE(book.contains(*id_b));
    b_remaining = book.remaining_quantity(*id_b);
    ASSERT_TRUE(b_remaining.has_value());
    EXPECT_EQ(b_remaining->get_quantity(), 30);

    EXPECT_FALSE(book.best_ask().has_value());
    auto best_bid = book.best_bid();
    ASSERT_TRUE(best_bid.has_value());
    EXPECT_EQ(*best_bid, *price);

    auto canceled = book.cancel(*id_b);
    ASSERT_TRUE(canceled.has_value());
    EXPECT_EQ(canceled->get_quantity(), 30);
    EXPECT_FALSE(book.best_bid().has_value());
    EXPECT_FALSE(book.contains(*id_b));
}


TEST(OrderBookTest, BuyMatchesBetterAskBeforeEarlierWorseAsk) {
    llme::OrderBook book;
    auto earlier_id = llme::OrderId::create_id(10);
    auto better_id = llme::OrderId::create_id(90);
    auto taker_id = llme::OrderId::create_id(20);
    auto worse_price = llme::Price::create_price(1002);
    auto better_price = llme::Price::create_price(1000);
    ASSERT_TRUE(earlier_id.has_value());
    ASSERT_TRUE(better_id.has_value());
    ASSERT_TRUE(taker_id.has_value());
    ASSERT_TRUE(worse_price.has_value());
    ASSERT_TRUE(better_price.has_value());

    auto first = book.add_limit(
        {*earlier_id, *worse_price, llme::Quantity{100},
         llme::Order::Direction::SELL}, 1);
    auto second = book.add_limit(
        {*better_id, *better_price, llme::Quantity{100},
         llme::Order::Direction::SELL}, 2);
    ASSERT_EQ(first.size(), 2);
    ASSERT_EQ(second.size(), 2);

    auto events = book.add_limit(
        {*taker_id, *worse_price, llme::Quantity{40},
         llme::Order::Direction::BUY}, 3);

    ASSERT_EQ(events.size(), 2);
    auto* accepted = std::get_if<llme::OrderAccepted>(&events[0].payload);
    auto* trade = std::get_if<llme::TradeExecuted>(&events[1].payload);
    ASSERT_NE(accepted, nullptr);
    ASSERT_NE(trade, nullptr);

    EXPECT_EQ(accepted->order_id, *taker_id);
    EXPECT_EQ(accepted->price, *worse_price);
    EXPECT_EQ(accepted->direction, llme::Order::Direction::BUY);
    EXPECT_EQ(accepted->original_quantity.get_quantity(), 40);
    EXPECT_EQ(trade->aggressor_id, *taker_id);
    EXPECT_EQ(trade->resting_id, *better_id);
    EXPECT_EQ(trade->price, *better_price);
    EXPECT_EQ(trade->deal_quantity.get_quantity(), 40);
    EXPECT_EQ(trade->aggressor_direction, llme::Order::Direction::BUY);
    EXPECT_EQ(events[0].input_seq, 3);
    EXPECT_EQ(events[1].input_seq, 3);
    EXPECT_EQ(events[0].event_seq, 5);
    EXPECT_EQ(events[1].event_seq, 6);

    EXPECT_TRUE(book.contains(*earlier_id));
    EXPECT_TRUE(book.contains(*better_id));
    auto earlier_remaining = book.remaining_quantity(*earlier_id);
    auto better_remaining = book.remaining_quantity(*better_id);
    ASSERT_TRUE(earlier_remaining.has_value());
    ASSERT_TRUE(better_remaining.has_value());
    EXPECT_EQ(earlier_remaining->get_quantity(), 100);
    EXPECT_EQ(better_remaining->get_quantity(), 60);
    EXPECT_FALSE(book.contains(*taker_id));
    EXPECT_FALSE(book.remaining_quantity(*taker_id).has_value());

    auto best_ask = book.best_ask();
    ASSERT_TRUE(best_ask.has_value());
    EXPECT_EQ(*best_ask, *better_price);
    EXPECT_FALSE(book.best_bid().has_value());
}

TEST(OrderBookTest, SellMatchesBetterBidBeforeEarlierWorseBid) {
    llme::OrderBook book;
    auto earlier_id = llme::OrderId::create_id(10);
    auto better_id = llme::OrderId::create_id(90);
    auto taker_id = llme::OrderId::create_id(20);
    auto worse_price = llme::Price::create_price(1000);
    auto better_price = llme::Price::create_price(1002);
    ASSERT_TRUE(earlier_id.has_value());
    ASSERT_TRUE(better_id.has_value());
    ASSERT_TRUE(taker_id.has_value());
    ASSERT_TRUE(worse_price.has_value());
    ASSERT_TRUE(better_price.has_value());

    auto first = book.add_limit(
        {*earlier_id, *worse_price, llme::Quantity{100},
         llme::Order::Direction::BUY}, 1);
    auto second = book.add_limit(
        {*better_id, *better_price, llme::Quantity{100},
         llme::Order::Direction::BUY}, 2);
    ASSERT_EQ(first.size(), 2);
    ASSERT_EQ(second.size(), 2);

    auto events = book.add_limit(
        {*taker_id, *worse_price, llme::Quantity{40},
         llme::Order::Direction::SELL}, 3);

    ASSERT_EQ(events.size(), 2);
    auto* accepted = std::get_if<llme::OrderAccepted>(&events[0].payload);
    auto* trade = std::get_if<llme::TradeExecuted>(&events[1].payload);
    ASSERT_NE(accepted, nullptr);
    ASSERT_NE(trade, nullptr);

    EXPECT_EQ(accepted->order_id, *taker_id);
    EXPECT_EQ(accepted->price, *worse_price);
    EXPECT_EQ(accepted->direction, llme::Order::Direction::SELL);
    EXPECT_EQ(accepted->original_quantity.get_quantity(), 40);
    EXPECT_EQ(trade->aggressor_id, *taker_id);
    EXPECT_EQ(trade->resting_id, *better_id);
    EXPECT_EQ(trade->price, *better_price);
    EXPECT_EQ(trade->deal_quantity.get_quantity(), 40);
    EXPECT_EQ(trade->aggressor_direction, llme::Order::Direction::SELL);
    EXPECT_EQ(events[0].input_seq, 3);
    EXPECT_EQ(events[1].input_seq, 3);
    EXPECT_EQ(events[0].event_seq, 5);
    EXPECT_EQ(events[1].event_seq, 6);

    EXPECT_TRUE(book.contains(*earlier_id));
    EXPECT_TRUE(book.contains(*better_id));
    auto earlier_remaining = book.remaining_quantity(*earlier_id);
    auto better_remaining = book.remaining_quantity(*better_id);
    ASSERT_TRUE(earlier_remaining.has_value());
    ASSERT_TRUE(better_remaining.has_value());
    EXPECT_EQ(earlier_remaining->get_quantity(), 100);
    EXPECT_EQ(better_remaining->get_quantity(), 60);
    EXPECT_FALSE(book.contains(*taker_id));
    EXPECT_FALSE(book.remaining_quantity(*taker_id).has_value());

    auto best_bid = book.best_bid();
    ASSERT_TRUE(best_bid.has_value());
    EXPECT_EQ(*best_bid, *better_price);
    EXPECT_FALSE(book.best_ask().has_value());
}

TEST(OrderBookTest, BuySweepsAskLevelsUntilLimitThenRests) {
    llme::OrderBook book;

    struct Input {
        std::uint64_t id;
        std::int64_t price;
        std::uint64_t quantity;
    };
    const Input asks[] = {
        {40, 1003, 100},  
        {20, 1001, 50},
        {10, 1000, 20},
    };

    std::uint64_t input_seq = 1;
    for (const auto& input : asks) {
        auto id = llme::OrderId::create_id(input.id);
        auto price = llme::Price::create_price(input.price);
        ASSERT_TRUE(id.has_value());
        ASSERT_TRUE(price.has_value());

        auto added = book.add_limit(
            {*id, *price, llme::Quantity{input.quantity},
             llme::Order::Direction::SELL},
            input_seq++);
        ASSERT_EQ(added.size(), 2);
    }

    auto taker_id = llme::OrderId::create_id(99);
    auto limit = llme::Price::create_price(1001);
    auto low_id = llme::OrderId::create_id(10);
    auto limit_id = llme::OrderId::create_id(20);
    auto untouched_id = llme::OrderId::create_id(40);
    ASSERT_TRUE(taker_id.has_value());
    ASSERT_TRUE(limit.has_value());
    ASSERT_TRUE(low_id.has_value());
    ASSERT_TRUE(limit_id.has_value());
    ASSERT_TRUE(untouched_id.has_value());

    auto events = book.add_limit(
        {*taker_id, *limit, llme::Quantity{100},
         llme::Order::Direction::BUY}, 4);

    ASSERT_EQ(events.size(), 4);
    auto* accepted = std::get_if<llme::OrderAccepted>(&events[0].payload);
    auto* trade1 = std::get_if<llme::TradeExecuted>(&events[1].payload);
    auto* trade2 = std::get_if<llme::TradeExecuted>(&events[2].payload);
    auto* rested = std::get_if<llme::OrderRested>(&events[3].payload);
    ASSERT_NE(accepted, nullptr);
    ASSERT_NE(trade1, nullptr);
    ASSERT_NE(trade2, nullptr);
    ASSERT_NE(rested, nullptr);

    EXPECT_EQ(accepted->order_id, *taker_id);
    EXPECT_EQ(accepted->direction, llme::Order::Direction::BUY);
    EXPECT_EQ(accepted->price, *limit);
    EXPECT_EQ(accepted->original_quantity.get_quantity(), 100);

    EXPECT_EQ(trade1->aggressor_id, *taker_id);
    EXPECT_EQ(trade1->resting_id, *low_id);
    EXPECT_EQ(trade1->price.get_price(), 1000);
    EXPECT_EQ(trade1->deal_quantity.get_quantity(), 20);
    EXPECT_EQ(trade1->aggressor_direction, llme::Order::Direction::BUY);
    EXPECT_EQ(trade2->aggressor_id, *taker_id);
    EXPECT_EQ(trade2->resting_id, *limit_id);
    EXPECT_EQ(trade2->price.get_price(), 1001);
    EXPECT_EQ(trade2->deal_quantity.get_quantity(), 50);
    EXPECT_EQ(trade2->aggressor_direction, llme::Order::Direction::BUY);

    EXPECT_EQ(rested->order_id, *taker_id);
    EXPECT_EQ(rested->direction, llme::Order::Direction::BUY);
    EXPECT_EQ(rested->price, *limit);
    EXPECT_EQ(rested->remaining_quantity.get_quantity(), 30);
    EXPECT_EQ(trade1->deal_quantity.get_quantity() +
                  trade2->deal_quantity.get_quantity() +
                  rested->remaining_quantity.get_quantity(), 100);

    for (std::size_t i = 0; i < events.size(); ++i) {
        EXPECT_EQ(events[i].input_seq, 4);
        EXPECT_EQ(events[i].event_seq, 7 + i);
    }

    EXPECT_FALSE(book.contains(*low_id));
    EXPECT_FALSE(book.contains(*limit_id));
    EXPECT_FALSE(book.remaining_quantity(*low_id).has_value());
    EXPECT_FALSE(book.remaining_quantity(*limit_id).has_value());
    EXPECT_TRUE(book.contains(*untouched_id));
    EXPECT_TRUE(book.contains(*taker_id));

    auto untouched = book.remaining_quantity(*untouched_id);
    auto remaining = book.remaining_quantity(*taker_id);
    ASSERT_TRUE(untouched.has_value());
    ASSERT_TRUE(remaining.has_value());
    EXPECT_EQ(untouched->get_quantity(), 100);
    EXPECT_EQ(remaining->get_quantity(), 30);

    auto best_bid = book.best_bid();
    auto best_ask = book.best_ask();
    ASSERT_TRUE(best_bid.has_value());
    ASSERT_TRUE(best_ask.has_value());
    EXPECT_EQ(best_bid->get_price(), 1001);
    EXPECT_EQ(best_ask->get_price(), 1003);
    EXPECT_TRUE(*best_bid < *best_ask);
}

TEST(OrderBookTest, SellSweepsBidLevelsUntilLimitThenRests) {
    llme::OrderBook book;

    struct Input {
        std::uint64_t id;
        std::int64_t price;
        std::uint64_t quantity;
    };
    const Input bids[] = {
        {40, 999, 100},  
        {20, 1001, 50},
        {10, 1002, 20},
    };

    std::uint64_t input_seq = 1;
    for (const auto& input : bids) {
        auto id = llme::OrderId::create_id(input.id);
        auto price = llme::Price::create_price(input.price);
        ASSERT_TRUE(id.has_value());
        ASSERT_TRUE(price.has_value());

        auto added = book.add_limit(
            {*id, *price, llme::Quantity{input.quantity},
             llme::Order::Direction::BUY},
            input_seq++);
        ASSERT_EQ(added.size(), 2);
    }

    auto taker_id = llme::OrderId::create_id(99);
    auto limit = llme::Price::create_price(1001);
    auto high_id = llme::OrderId::create_id(10);
    auto limit_id = llme::OrderId::create_id(20);
    auto untouched_id = llme::OrderId::create_id(40);
    ASSERT_TRUE(taker_id.has_value());
    ASSERT_TRUE(limit.has_value());
    ASSERT_TRUE(high_id.has_value());
    ASSERT_TRUE(limit_id.has_value());
    ASSERT_TRUE(untouched_id.has_value());

    auto events = book.add_limit(
        {*taker_id, *limit, llme::Quantity{100},
         llme::Order::Direction::SELL}, 4);

    ASSERT_EQ(events.size(), 4);
    auto* accepted = std::get_if<llme::OrderAccepted>(&events[0].payload);
    auto* trade1 = std::get_if<llme::TradeExecuted>(&events[1].payload);
    auto* trade2 = std::get_if<llme::TradeExecuted>(&events[2].payload);
    auto* rested = std::get_if<llme::OrderRested>(&events[3].payload);
    ASSERT_NE(accepted, nullptr);
    ASSERT_NE(trade1, nullptr);
    ASSERT_NE(trade2, nullptr);
    ASSERT_NE(rested, nullptr);

    EXPECT_EQ(accepted->order_id, *taker_id);
    EXPECT_EQ(accepted->direction, llme::Order::Direction::SELL);
    EXPECT_EQ(accepted->price, *limit);
    EXPECT_EQ(accepted->original_quantity.get_quantity(), 100);

    EXPECT_EQ(trade1->aggressor_id, *taker_id);
    EXPECT_EQ(trade1->resting_id, *high_id);
    EXPECT_EQ(trade1->price.get_price(), 1002);
    EXPECT_EQ(trade1->deal_quantity.get_quantity(), 20);
    EXPECT_EQ(trade1->aggressor_direction, llme::Order::Direction::SELL);
    EXPECT_EQ(trade2->aggressor_id, *taker_id);
    EXPECT_EQ(trade2->resting_id, *limit_id);
    EXPECT_EQ(trade2->price.get_price(), 1001);
    EXPECT_EQ(trade2->deal_quantity.get_quantity(), 50);
    EXPECT_EQ(trade2->aggressor_direction, llme::Order::Direction::SELL);

    EXPECT_EQ(rested->order_id, *taker_id);
    EXPECT_EQ(rested->direction, llme::Order::Direction::SELL);
    EXPECT_EQ(rested->price, *limit);
    EXPECT_EQ(rested->remaining_quantity.get_quantity(), 30);
    EXPECT_EQ(trade1->deal_quantity.get_quantity() +
                  trade2->deal_quantity.get_quantity() +
                  rested->remaining_quantity.get_quantity(), 100);

    for (std::size_t i = 0; i < events.size(); ++i) {
        EXPECT_EQ(events[i].input_seq, 4);
        EXPECT_EQ(events[i].event_seq, 7 + i);
    }

    EXPECT_FALSE(book.contains(*high_id));
    EXPECT_FALSE(book.contains(*limit_id));
    EXPECT_FALSE(book.remaining_quantity(*high_id).has_value());
    EXPECT_FALSE(book.remaining_quantity(*limit_id).has_value());
    EXPECT_TRUE(book.contains(*untouched_id));
    EXPECT_TRUE(book.contains(*taker_id));

    auto untouched = book.remaining_quantity(*untouched_id);
    auto remaining = book.remaining_quantity(*taker_id);
    ASSERT_TRUE(untouched.has_value());
    ASSERT_TRUE(remaining.has_value());
    EXPECT_EQ(untouched->get_quantity(), 100);
    EXPECT_EQ(remaining->get_quantity(), 30);

    auto best_bid = book.best_bid();
    auto best_ask = book.best_ask();
    ASSERT_TRUE(best_bid.has_value());
    ASSERT_TRUE(best_ask.has_value());
    EXPECT_EQ(best_bid->get_price(), 999);
    EXPECT_EQ(best_ask->get_price(), 1001);
    EXPECT_TRUE(*best_bid < *best_ask);
}

TEST(OrderBookTest, SweepAllLevelsClearsBookInBothDirections) {
    for (auto aggressor_direction :
         {llme::Order::Direction::BUY, llme::Order::Direction::SELL}) {
        llme::OrderBook book;
        const bool buying =
            aggressor_direction == llme::Order::Direction::BUY;
        auto resting_direction = buying
            ? llme::Order::Direction::SELL
            : llme::Order::Direction::BUY;

        struct Input {
            std::uint64_t id;
            std::int64_t price;
            std::uint64_t quantity;
        };
        const Input inputs[] = {
            {90, 1000, 20},
            {10, 1001, 30},
            {50, 1001, 40},
        };

        std::uint64_t input_seq = 1;
        for (const auto& input : inputs) {
            auto id = llme::OrderId::create_id(input.id);
            auto price = llme::Price::create_price(input.price);
            ASSERT_TRUE(id.has_value());
            ASSERT_TRUE(price.has_value());

            auto added = book.add_limit(
                {*id, *price, llme::Quantity{input.quantity},
                 resting_direction},
                input_seq++);
            ASSERT_EQ(added.size(), 2);
        }

        auto taker_id = llme::OrderId::create_id(99);
        auto limit = llme::Price::create_price(buying ? 1001 : 1000);
        ASSERT_TRUE(taker_id.has_value());
        ASSERT_TRUE(limit.has_value());

        auto events = book.add_limit(
            {*taker_id, *limit, llme::Quantity{90},
             aggressor_direction},
            4);

        ASSERT_EQ(events.size(), 4);
        auto* accepted =
            std::get_if<llme::OrderAccepted>(&events[0].payload);
        ASSERT_NE(accepted, nullptr);
        EXPECT_EQ(accepted->order_id, *taker_id);
        EXPECT_EQ(accepted->price, *limit);
        EXPECT_EQ(accepted->direction, aggressor_direction);
        EXPECT_EQ(accepted->original_quantity.get_quantity(), 90);

        const std::uint64_t expected_ids[] = {
            buying ? 90u : 10u,
            buying ? 10u : 50u,
            buying ? 50u : 90u,
        };
        const std::int64_t expected_prices[] = {
            buying ? 1000 : 1001,
            1001,
            buying ? 1001 : 1000,
        };
        const std::uint64_t expected_quantities[] = {
            buying ? 20u : 30u,
            buying ? 30u : 40u,
            buying ? 40u : 20u,
        };

        std::uint64_t total_filled = 0;
        for (std::size_t i = 0; i < 3; ++i) {
            auto* trade =
                std::get_if<llme::TradeExecuted>(&events[i + 1].payload);
            ASSERT_NE(trade, nullptr);
            EXPECT_EQ(trade->aggressor_id, *taker_id);
            EXPECT_EQ(trade->resting_id.id(), expected_ids[i]);
            EXPECT_EQ(trade->price.get_price(), expected_prices[i]);
            EXPECT_EQ(trade->deal_quantity.get_quantity(),
                      expected_quantities[i]);
            EXPECT_EQ(trade->aggressor_direction, aggressor_direction);
            total_filled += trade->deal_quantity.get_quantity();
        }
        EXPECT_EQ(total_filled, 90);

        for (std::size_t i = 0; i < events.size(); ++i) {
            EXPECT_EQ(events[i].input_seq, 4);
            EXPECT_EQ(events[i].event_seq, 7 + i);
        }

        for (const auto& input : inputs) {
            auto id = llme::OrderId::create_id(input.id);
            ASSERT_TRUE(id.has_value());
            EXPECT_FALSE(book.contains(*id));
            EXPECT_FALSE(book.remaining_quantity(*id).has_value());
        }
        EXPECT_FALSE(book.contains(*taker_id));
        EXPECT_FALSE(book.remaining_quantity(*taker_id).has_value());
        EXPECT_FALSE(book.best_bid().has_value());
        EXPECT_FALSE(book.best_ask().has_value());
    }
}

// helper_function to test cancel at different position of 3 rested orders 
static void CheckGlobalCancelAtPosition(std::size_t canceled_position) {
    ASSERT_LT(canceled_position, 3);

    for (auto direction :
         {llme::Order::Direction::BUY, llme::Order::Direction::SELL}) {
        llme::OrderBook book;
        auto price = llme::Price::create_price(1000);
        ASSERT_TRUE(price.has_value());

        const std::uint64_t raw_ids[] = {90, 10, 40};
        const std::uint64_t quantities[] = {100, 50, 30};

        for (std::size_t i = 0; i < 3; ++i) {
            auto id = llme::OrderId::create_id(raw_ids[i]);
            ASSERT_TRUE(id.has_value());

            auto events = book.add_limit(
                {*id, *price, llme::Quantity{quantities[i]}, direction},
                i + 1);
            ASSERT_EQ(events.size(), 2);
            ASSERT_TRUE(book.contains(*id));
        }

        auto canceled_id =
            llme::OrderId::create_id(raw_ids[canceled_position]);
        ASSERT_TRUE(canceled_id.has_value());

        auto canceled = book.cancel(*canceled_id);
        ASSERT_TRUE(canceled.has_value());
        EXPECT_EQ(canceled->get_quantity(), quantities[canceled_position]);
        EXPECT_FALSE(book.contains(*canceled_id));
        EXPECT_FALSE(book.remaining_quantity(*canceled_id).has_value());

        std::vector<std::uint64_t> surviving_ids;
        std::vector<std::uint64_t> surviving_quantities;
        std::uint64_t surviving_total = 0;

        for (std::size_t i = 0; i < 3; ++i) {
            if (i == canceled_position) {
                continue;
            }

            auto id = llme::OrderId::create_id(raw_ids[i]);
            ASSERT_TRUE(id.has_value());
            EXPECT_TRUE(book.contains(*id));
            auto remaining = book.remaining_quantity(*id);
            ASSERT_TRUE(remaining.has_value());
            EXPECT_EQ(remaining->get_quantity(), quantities[i]);

            surviving_ids.push_back(raw_ids[i]);
            surviving_quantities.push_back(quantities[i]);
            surviving_total += quantities[i];
        }

        auto best = direction == llme::Order::Direction::BUY
            ? book.best_bid() : book.best_ask();
        ASSERT_TRUE(best.has_value());
        EXPECT_EQ(*best, *price);
        if (direction == llme::Order::Direction::BUY) {
            EXPECT_FALSE(book.best_ask().has_value());
        } else {
            EXPECT_FALSE(book.best_bid().has_value());
        }

        auto taker_id = llme::OrderId::create_id(99);
        ASSERT_TRUE(taker_id.has_value());
        auto taker_direction = direction == llme::Order::Direction::BUY
            ? llme::Order::Direction::SELL
            : llme::Order::Direction::BUY;

        auto events = book.add_limit(
            {*taker_id, *price, llme::Quantity{surviving_total},
             taker_direction},
            4);

        ASSERT_EQ(events.size(), 3);
        auto* accepted =
            std::get_if<llme::OrderAccepted>(&events[0].payload);
        ASSERT_NE(accepted, nullptr);
        EXPECT_EQ(accepted->order_id, *taker_id);
        EXPECT_EQ(accepted->price, *price);
        EXPECT_EQ(accepted->direction, taker_direction);
        EXPECT_EQ(accepted->original_quantity.get_quantity(),
                  surviving_total);

        std::uint64_t total_filled = 0;
        for (std::size_t i = 0; i < surviving_ids.size(); ++i) {
            auto* trade =
                std::get_if<llme::TradeExecuted>(&events[i + 1].payload);
            ASSERT_NE(trade, nullptr);
            EXPECT_EQ(trade->aggressor_id, *taker_id);
            EXPECT_EQ(trade->resting_id.id(), surviving_ids[i]);
            EXPECT_EQ(trade->price, *price);
            EXPECT_EQ(trade->deal_quantity.get_quantity(),
                      surviving_quantities[i]);
            EXPECT_EQ(trade->aggressor_direction, taker_direction);
            total_filled += trade->deal_quantity.get_quantity();
        }
        EXPECT_EQ(total_filled, surviving_total);

        // doesn't produce the event_seq。
        for (std::size_t i = 0; i < events.size(); ++i) {
            EXPECT_EQ(events[i].input_seq, 4);
            EXPECT_EQ(events[i].event_seq, 7 + i);
        }

        for (auto raw_id : raw_ids) {
            auto id = llme::OrderId::create_id(raw_id);
            ASSERT_TRUE(id.has_value());
            EXPECT_FALSE(book.contains(*id));
            EXPECT_FALSE(book.remaining_quantity(*id).has_value());
        }
        EXPECT_FALSE(book.contains(*taker_id));
        EXPECT_FALSE(book.remaining_quantity(*taker_id).has_value());
        EXPECT_FALSE(book.best_bid().has_value());
        EXPECT_FALSE(book.best_ask().has_value());
    }
}

TEST(OrderBookTest, CancelFrontByGlobalId) {
    CheckGlobalCancelAtPosition(0);
}

TEST(OrderBookTest, CancelMiddleByGlobalId) {
    CheckGlobalCancelAtPosition(1);
}

TEST(OrderBookTest, CancelTailByGlobalId) {
    CheckGlobalCancelAtPosition(2);
}

TEST(OrderBookTest, CancelPartiallyFilledOrderByGlobalId) {
    for (auto direction :
         {llme::Order::Direction::BUY, llme::Order::Direction::SELL}) {
        llme::OrderBook book;
        auto maker_id = llme::OrderId::create_id(90);
        auto taker_id = llme::OrderId::create_id(10);
        auto price = llme::Price::create_price(1000);
        ASSERT_TRUE(maker_id.has_value());
        ASSERT_TRUE(taker_id.has_value());
        ASSERT_TRUE(price.has_value());

        auto opposite = direction == llme::Order::Direction::BUY
            ? llme::Order::Direction::SELL
            : llme::Order::Direction::BUY;

        auto added = book.add_limit(
            {*maker_id, *price, llme::Quantity{100}, direction}, 1);
        ASSERT_EQ(added.size(), 2);

        auto filled = book.add_limit(
            {*taker_id, *price, llme::Quantity{30}, opposite}, 2);
        ASSERT_EQ(filled.size(), 2);
        auto* trade = std::get_if<llme::TradeExecuted>(&filled[1].payload);
        ASSERT_NE(trade, nullptr);
        EXPECT_EQ(trade->aggressor_id, *taker_id);
        EXPECT_EQ(trade->resting_id, *maker_id);
        EXPECT_EQ(trade->price, *price);
        EXPECT_EQ(trade->deal_quantity.get_quantity(), 30);
        EXPECT_EQ(trade->aggressor_direction, opposite);

        auto remaining = book.remaining_quantity(*maker_id);
        ASSERT_TRUE(remaining.has_value());
        ASSERT_EQ(remaining->get_quantity(), 70);

        auto canceled = book.cancel(*maker_id);
        ASSERT_TRUE(canceled.has_value());
        EXPECT_EQ(canceled->get_quantity(), 70);
        EXPECT_EQ(trade->deal_quantity.get_quantity() +
                      canceled->get_quantity(), 100);

        EXPECT_FALSE(book.contains(*maker_id));
        EXPECT_FALSE(book.remaining_quantity(*maker_id).has_value());
        EXPECT_FALSE(book.contains(*taker_id));
        EXPECT_FALSE(book.remaining_quantity(*taker_id).has_value());
        EXPECT_FALSE(book.best_bid().has_value());
        EXPECT_FALSE(book.best_ask().has_value());
    }
}

TEST(OrderBookTest, CancelLastOrderAtBestLevelUpdatesBestPrice) {
    for (auto direction :
         {llme::Order::Direction::BUY, llme::Order::Direction::SELL}) {
        llme::OrderBook book;
        const bool buying = direction == llme::Order::Direction::BUY;

        auto best_id = llme::OrderId::create_id(90);
        auto other_id = llme::OrderId::create_id(10);
        auto best_price = llme::Price::create_price(buying ? 1002 : 1000);
        auto other_price = llme::Price::create_price(buying ? 1000 : 1002);
        ASSERT_TRUE(best_id.has_value());
        ASSERT_TRUE(other_id.has_value());
        ASSERT_TRUE(best_price.has_value());
        ASSERT_TRUE(other_price.has_value());

        auto first = book.add_limit(
            {*best_id, *best_price, llme::Quantity{100}, direction}, 1);
        auto second = book.add_limit(
            {*other_id, *other_price, llme::Quantity{50}, direction}, 2);
        ASSERT_EQ(first.size(), 2);
        ASSERT_EQ(second.size(), 2);

        auto best = buying ? book.best_bid() : book.best_ask();
        ASSERT_TRUE(best.has_value());
        ASSERT_EQ(*best, *best_price);

        auto canceled = book.cancel(*best_id);
        ASSERT_TRUE(canceled.has_value());
        EXPECT_EQ(canceled->get_quantity(), 100);
        EXPECT_FALSE(book.contains(*best_id));
        EXPECT_FALSE(book.remaining_quantity(*best_id).has_value());

        best = buying ? book.best_bid() : book.best_ask();
        ASSERT_TRUE(best.has_value());
        EXPECT_EQ(*best, *other_price);
        EXPECT_TRUE(book.contains(*other_id));
        auto remaining = book.remaining_quantity(*other_id);
        ASSERT_TRUE(remaining.has_value());
        EXPECT_EQ(remaining->get_quantity(), 50);

        if (buying) {
            EXPECT_FALSE(book.best_ask().has_value());
        } else {
            EXPECT_FALSE(book.best_bid().has_value());
        }

        auto canceled_other = book.cancel(*other_id);
        ASSERT_TRUE(canceled_other.has_value());
        EXPECT_EQ(canceled_other->get_quantity(), 50);
        EXPECT_FALSE(book.contains(*other_id));
        EXPECT_FALSE(book.remaining_quantity(*other_id).has_value());
        EXPECT_FALSE(book.best_bid().has_value());
        EXPECT_FALSE(book.best_ask().has_value());
    }
}

TEST(OrderBookTest, FailedGlobalCancelsPreserveBookAndEventSequence) {
    for (auto direction :
         {llme::Order::Direction::BUY, llme::Order::Direction::SELL}) {
        llme::OrderBook book;
        const bool buying = direction == llme::Order::Direction::BUY;
        auto opposite = buying
            ? llme::Order::Direction::SELL
            : llme::Order::Direction::BUY;

        auto keeper_id = llme::OrderId::create_id(1);
        auto canceled_id = llme::OrderId::create_id(2);
        auto filled_id = llme::OrderId::create_id(3);
        auto taker_id = llme::OrderId::create_id(4);
        auto next_id = llme::OrderId::create_id(5);
        auto missing_id = llme::OrderId::create_id(99);
        auto keeper_price = llme::Price::create_price(1000);
        auto better_price = llme::Price::create_price(buying ? 1001 : 999);
        ASSERT_TRUE(keeper_id.has_value());
        ASSERT_TRUE(canceled_id.has_value());
        ASSERT_TRUE(filled_id.has_value());
        ASSERT_TRUE(taker_id.has_value());
        ASSERT_TRUE(next_id.has_value());
        ASSERT_TRUE(missing_id.has_value());
        ASSERT_TRUE(keeper_price.has_value());
        ASSERT_TRUE(better_price.has_value());

        auto first = book.add_limit(
            {*keeper_id, *keeper_price, llme::Quantity{100}, direction}, 1);
        auto second = book.add_limit(
            {*canceled_id, *keeper_price, llme::Quantity{50}, direction}, 2);
        auto third = book.add_limit(
            {*filled_id, *better_price, llme::Quantity{20}, direction}, 3);
        ASSERT_EQ(first.size(), 2);
        ASSERT_EQ(second.size(), 2);
        ASSERT_EQ(third.size(), 2);

        auto canceled = book.cancel(*canceled_id);
        ASSERT_TRUE(canceled.has_value());
        ASSERT_EQ(canceled->get_quantity(), 50);

        auto filled = book.add_limit(
            {*taker_id, *better_price, llme::Quantity{20}, opposite}, 4);
        ASSERT_EQ(filled.size(), 2);
        auto* trade = std::get_if<llme::TradeExecuted>(&filled[1].payload);
        ASSERT_NE(trade, nullptr);
        ASSERT_EQ(trade->resting_id, *filled_id);
        EXPECT_EQ(trade->aggressor_id, *taker_id);
        EXPECT_EQ(trade->price, *better_price);
        EXPECT_EQ(trade->deal_quantity.get_quantity(), 20);
        EXPECT_EQ(trade->aggressor_direction, opposite);

        const llme::OrderId failed_ids[] = {
            *missing_id, *canceled_id, *filled_id, *taker_id
        };

        for (const auto& failed_id : failed_ids) {
            auto result = book.cancel(failed_id);
            EXPECT_FALSE(result.has_value());
            EXPECT_FALSE(book.contains(failed_id));
            EXPECT_FALSE(book.remaining_quantity(failed_id).has_value());

            EXPECT_TRUE(book.contains(*keeper_id));
            auto remaining = book.remaining_quantity(*keeper_id);
            ASSERT_TRUE(remaining.has_value());
            EXPECT_EQ(remaining->get_quantity(), 100);

            auto best = buying ? book.best_bid() : book.best_ask();
            ASSERT_TRUE(best.has_value());
            EXPECT_EQ(*best, *keeper_price);
            if (buying) {
                EXPECT_FALSE(book.best_ask().has_value());
            } else {
                EXPECT_FALSE(book.best_bid().has_value());
            }
        }

        // 已有 6 个挂单事件和 2 个新增/成交事件。
        // 当前 cancel(ID) 不生成事件，失败撤单也不能消耗事件序号。
        auto next = book.add_limit(
            {*next_id, *keeper_price, llme::Quantity{1}, direction}, 5);
        ASSERT_EQ(next.size(), 2);
        ASSERT_TRUE(std::holds_alternative<llme::OrderAccepted>(
            next[0].payload));
        ASSERT_TRUE(std::holds_alternative<llme::OrderRested>(
            next[1].payload));
        EXPECT_EQ(next[0].input_seq, 5);
        EXPECT_EQ(next[1].input_seq, 5);
        EXPECT_EQ(next[0].event_seq, 9);
        EXPECT_EQ(next[1].event_seq, 10);

        EXPECT_TRUE(book.contains(*next_id));
        auto remaining = book.remaining_quantity(*next_id);
        ASSERT_TRUE(remaining.has_value());
        EXPECT_EQ(remaining->get_quantity(), 1);
    }
}

TEST(OrderBookTest, FixedCommandSequenceProducesDeterministicResults) {
    llme::OrderBook first_book;
    llme::OrderBook second_book;

    // 比较每个事件的全部业务字段及两个序号。
    auto expect_same_events = [](
        const std::vector<llme::Event>& first,
        const std::vector<llme::Event>& second) {
        ASSERT_EQ(first.size(), second.size());

        for (std::size_t i = 0; i < first.size(); ++i) {
            EXPECT_EQ(first[i].input_seq, second[i].input_seq);
            EXPECT_EQ(first[i].event_seq, second[i].event_seq);
            ASSERT_EQ(first[i].payload.index(), second[i].payload.index());

            if (const auto* a =
                    std::get_if<llme::OrderAccepted>(&first[i].payload)) {
                const auto* b =
                    std::get_if<llme::OrderAccepted>(&second[i].payload);
                ASSERT_NE(b, nullptr);
                EXPECT_EQ(a->order_id, b->order_id);
                EXPECT_EQ(a->direction, b->direction);
                EXPECT_EQ(a->price, b->price);
                EXPECT_EQ(a->original_quantity, b->original_quantity);
            } else if (const auto* a =
                           std::get_if<llme::OrderRejected>(&first[i].payload)) {
                const auto* b =
                    std::get_if<llme::OrderRejected>(&second[i].payload);
                ASSERT_NE(b, nullptr);
                EXPECT_EQ(a->order_id, b->order_id);
                EXPECT_EQ(a->failure, b->failure);
            } else if (const auto* a =
                           std::get_if<llme::TradeExecuted>(&first[i].payload)) {
                const auto* b =
                    std::get_if<llme::TradeExecuted>(&second[i].payload);
                ASSERT_NE(b, nullptr);
                EXPECT_EQ(a->aggressor_id, b->aggressor_id);
                EXPECT_EQ(a->resting_id, b->resting_id);
                EXPECT_EQ(a->price, b->price);
                EXPECT_EQ(a->deal_quantity, b->deal_quantity);
                EXPECT_EQ(a->aggressor_direction, b->aggressor_direction);
            } else if (const auto* a =
                           std::get_if<llme::OrderRested>(&first[i].payload)) {
                const auto* b =
                    std::get_if<llme::OrderRested>(&second[i].payload);
                ASSERT_NE(b, nullptr);
                EXPECT_EQ(a->order_id, b->order_id);
                EXPECT_EQ(a->direction, b->direction);
                EXPECT_EQ(a->price, b->price);
                EXPECT_EQ(a->remaining_quantity, b->remaining_quantity);
            } else {
                FAIL() << "Unhandled event payload";
            }
        }
    };

    auto id_a = llme::OrderId::create_id(1);
    auto id_b = llme::OrderId::create_id(2);
    auto id_c = llme::OrderId::create_id(3);
    auto id_d = llme::OrderId::create_id(4);
    auto id_e = llme::OrderId::create_id(5);
    auto price_999 = llme::Price::create_price(999);
    auto price_1000 = llme::Price::create_price(1000);
    auto price_1001 = llme::Price::create_price(1001);
    auto price_1002 = llme::Price::create_price(1002);
    ASSERT_TRUE(id_a.has_value());
    ASSERT_TRUE(id_b.has_value());
    ASSERT_TRUE(id_c.has_value());
    ASSERT_TRUE(id_d.has_value());
    ASSERT_TRUE(id_e.has_value());
    ASSERT_TRUE(price_999.has_value());
    ASSERT_TRUE(price_1000.has_value());
    ASSERT_TRUE(price_1001.has_value());
    ASSERT_TRUE(price_1002.has_value());

    const std::vector<llme::AddLimitCommand> commands = {
        {*id_a, *price_1000, llme::Quantity{50}, llme::Order::Direction::SELL},
        {*id_b, *price_1001, llme::Quantity{40}, llme::Order::Direction::SELL},
        {*id_c, *price_1001, llme::Quantity{70}, llme::Order::Direction::BUY},
        {*id_d, *price_999, llme::Quantity{30}, llme::Order::Direction::BUY},
    };

    std::uint64_t input_seq = 1;
    for (const auto& command : commands) {
        auto first = first_book.add_limit(command, input_seq);
        auto second = second_book.add_limit(command, input_seq);
        expect_same_events(first, second);
        ++input_seq;
    }

    auto canceled_first = first_book.cancel(*id_d);
    auto canceled_second = second_book.cancel(*id_d);
    ASSERT_TRUE(canceled_first.has_value());
    ASSERT_TRUE(canceled_second.has_value());
    EXPECT_EQ(canceled_first->get_quantity(), 30);
    EXPECT_EQ(*canceled_first, *canceled_second);

    // 已撤销的 ID 再次新增，两个订单簿都必须拒绝。
    llme::AddLimitCommand reused{
        *id_d, *price_999, llme::Quantity{10}, llme::Order::Direction::BUY};
    auto rejected_first = first_book.add_limit(reused, 5);
    auto rejected_second = second_book.add_limit(reused, 5);
    ASSERT_EQ(rejected_first.size(), 1);
    ASSERT_EQ(rejected_second.size(), 1);
    ASSERT_TRUE(std::holds_alternative<llme::OrderRejected>(
        rejected_first[0].payload));
    expect_same_events(rejected_first, rejected_second);

    llme::AddLimitCommand final_command{
        *id_e, *price_1002, llme::Quantity{25}, llme::Order::Direction::SELL};
    auto final_first = first_book.add_limit(final_command, 6);
    auto final_second = second_book.add_limit(final_command, 6);
    ASSERT_EQ(final_first.size(), 2);
    ASSERT_EQ(final_second.size(), 2);
    expect_same_events(final_first, final_second);

    auto first_bid = first_book.best_bid();
    auto second_bid = second_book.best_bid();
    EXPECT_FALSE(first_bid.has_value());
    EXPECT_FALSE(second_bid.has_value());

    auto first_ask = first_book.best_ask();
    auto second_ask = second_book.best_ask();
    ASSERT_TRUE(first_ask.has_value());
    ASSERT_TRUE(second_ask.has_value());
    EXPECT_EQ(*first_ask, *price_1001);
    EXPECT_EQ(*first_ask, *second_ask);

    const llme::OrderId ids[] = {*id_a, *id_b, *id_c, *id_d, *id_e};
    const bool expected_active[] = {false, true, false, false, true};
    const std::uint64_t expected_remaining[] = {0, 20, 0, 0, 25};

    for (std::size_t i = 0; i < 5; ++i) {
        EXPECT_EQ(first_book.contains(ids[i]), expected_active[i]);
        EXPECT_EQ(second_book.contains(ids[i]), expected_active[i]);

        auto first_remaining = first_book.remaining_quantity(ids[i]);
        auto second_remaining = second_book.remaining_quantity(ids[i]);
        ASSERT_EQ(first_remaining.has_value(), expected_active[i]);
        ASSERT_EQ(second_remaining.has_value(), expected_active[i]);

        if (expected_active[i]) {
            EXPECT_EQ(first_remaining->get_quantity(), expected_remaining[i]);
            EXPECT_EQ(*first_remaining, *second_remaining);
        }
    }
}