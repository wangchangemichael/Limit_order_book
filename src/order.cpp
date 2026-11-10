#include "llme/order.hpp"

llme::Order::Order(llme::OrderId id_, llme::Quantity initial_quantity, llme::Price price,
                   Direction d)
    : id(id_), direction(d), p(price), total(initial_quantity), left(initial_quantity) {}

llme::OrderId llme::Order::query_id() const { return id; }

llme::Quantity llme::Order::query_total() const { return total; }
llme::Quantity llme::Order::query_left() const { return left; }

llme::Price llme::Order::query_price() const { return p; }

llme::Order::Direction llme::Order::query_direction() const { return direction; }

std::optional<llme::Order> llme::Order::create_order(llme::OrderId id_,
                                                     llme::Quantity initial_quantity,
                                                     llme::Price price, Direction d) {
        if (initial_quantity.get_quantity() > 1000000 || initial_quantity.get_quantity() == 0)
                return std::nullopt;
        return llme::Order(id_, initial_quantity, price, d);
}

bool llme::Order::apply_fill(llme::Quantity q) {
        if (q.get_quantity() == 0 || total < left)
                return false;
        return left.try_subtract(q);
}
