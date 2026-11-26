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
        class OrderHandle {
                friend class PriceLevel;

              public:
                llme::OrderId id() const;
                llme::Quantity left() const;
                bool refers_to(const llme::Order &) const;

              private:
                std::list<llme::Order>::iterator iter;
                explicit OrderHandle(std::list<llme::Order>::iterator);
        };

        llme::Price query_price() const;
        llme::Order::Direction query_direction() const;
        llme::Quantity query_left() const;
        std::size_t query_order_number() const;
        bool is_empty() const;
        bool insert(const llme::Order &);
        std::optional<llme::OrderId> front_id() const;
        std::optional<llme::Quantity> cancel(llme::OrderId);
        llme::Quantity cancel(OrderHandle);
        bool apply_front_fill(llme::Quantity);
        std::optional<OrderHandle> insert_with_handle(const llme::Order &);
        void check_invariants() const;
        const std::list<llme::Order> &orders() const;

      private:
        llme::Price limited_price;
        std::list<llme::Order> queue;
        llme::Quantity left_total;
        llme::Order::Direction direction;
};

} // namespace llme

#endif