#ifndef INCLUDE_PRICE_LEVEL_HPP
#define INCLUDE_PRICE_LEVEL_HPP

#include "llme/order.hpp"
#include "llme/price.hpp"
#include "llme/quantity.hpp"
#include <cstddef>
#include <list>
#include <optional>
namespace llme {
class PriceLevel {
      public:
        PriceLevel(llme::Price, llme::Order::Direction);

        llme::Price query_price() const;
        llme::Order::Direction query_direction() const;
        llme::Quantity query_left() const;
        std::size_t query_order_number() const;
        bool is_empty() const;
        bool insert(const llme::Order &);
        std::optional<llme::OrderId> front_id() const;
        std::optional<llme::Quantity> cancel(llme::OrderId);
        bool apply_front_fill(llme::Quantity);

      private:
        llme::Price limited_price;
        std::list<llme::Order> queue;
        llme::Quantity left_total;
        llme::Order::Direction direction;
};

} // namespace llme

#endif