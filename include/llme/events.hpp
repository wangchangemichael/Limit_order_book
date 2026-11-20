#ifndef INCLUDE_EVENTS_HPP
#define INCLUDE_EVENTS_HPP

#include "llme/order.hpp"
#include "llme/order_id.hpp"
#include "llme/price.hpp"
#include "llme/quantity.hpp"
#include <cstdint>
#include <variant>

namespace llme {

enum struct Failure { ORDER_NOT_FOUND, ORDER_INVALID_QUANTITY, ID_IN_HISTORY };
struct CancelSuccess {
        std::uint64_t input_seq;
        llme::OrderId id;
        llme::Quantity canceled_quantity;
};

struct CancelFailure {
        std::uint64_t input_seq;
        llme::OrderId id;
        Failure reason;
};

using CancelEvent = std::variant<CancelSuccess, CancelFailure>;

struct OrderAccepted {
        llme::OrderId order_id;
        llme::Order::Direction direction;
        llme::Price price;
        llme::Quantity original_quantity;
};

struct OrderRejected {
        llme::OrderId order_id;
        Failure failure;
};

struct OrderRested {
        llme::OrderId order_id;
        llme::Order::Direction direction;
        llme::Price price;
        llme::Quantity remaining_quantity;
};

struct TradeExecuted {
        llme::OrderId aggressor_id;
        llme::OrderId resting_id;
        llme::Price price;
        llme::Quantity deal_quantity;
        llme::Order::Direction aggressor_direction;
};

using EventPayload = std::variant<OrderAccepted, OrderRejected, OrderRested, TradeExecuted>;

struct Event {
        std::uint64_t input_seq;
        std::uint64_t event_seq;
        EventPayload payload;
};

} // namespace llme

#endif