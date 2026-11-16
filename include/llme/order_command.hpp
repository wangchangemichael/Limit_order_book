#ifndef INCLUDE_ORDER_COMMAND
#define INCLUDE_ORDER_COMMAND

#include "llme/order.hpp"
#include "llme/order_id.hpp"
#include "llme/price.hpp"
#include "llme/quantity.hpp"
#include <cstdint>
#include <variant>

namespace llme {
struct AddLimitCommand {
        llme::OrderId id;
        llme::Price price;
        llme::Quantity quantity;
        llme::Order::Direction direction;
};

struct CancelCommand {
        llme::OrderId id;
};

using OrderCommand = std::variant<AddLimitCommand, CancelCommand>;

struct CommandWrapper {
        std::uint64_t input_seq;
        std::uint64_t timestamp_ns; // ns since Unix epoch
        OrderCommand command;
};

struct CommandIdReader {
        llme::OrderId operator()(const AddLimitCommand &) const;
        llme::OrderId operator()(const CancelCommand &) const;
};

} // namespace llme

#endif