#ifndef INCLUDE_ORDER_HPP
#define INCLUDE_ORDER_HPP

#include "llme/order_id.hpp"
#include "llme/price.hpp"
#include "llme/quantity.hpp"
#include <optional>

namespace llme {

class Order {

      public:
        enum class Direction { BUY, SELL };
        static std::optional<Order> create_order(llme::OrderId, llme::Quantity initial_quantity,
                                                 llme::Price price, Direction);
        bool apply_fill(llme::Quantity);
        llme::Price query_price() const;
        llme::Quantity query_total() const;
        llme::Quantity query_left() const;
        llme::Order::Direction query_direction() const;
        llme::OrderId query_id() const;

      private:
        llme::OrderId id;
        llme::Quantity total;
        llme::Quantity left;
        llme::Price p;
        Direction direction;
        Order(llme::OrderId, llme::Quantity initial_quantity, llme::Price price, Direction);
};

} // namespace llme

#endif