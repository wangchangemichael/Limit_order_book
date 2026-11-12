#include "llme/price_level.hpp"
#include <algorithm>

llme::PriceLevel::PriceLevel(llme::Price p, llme::Order::Direction d)
    : limited_price(p), queue(), left_total(0), direction(d) {}

bool llme::PriceLevel::is_empty() const { return queue.empty(); }

llme::Order::Direction llme::PriceLevel::query_direction() const { return direction; }

llme::Quantity llme::PriceLevel::query_left() const { return left_total; }

std::size_t llme::PriceLevel::query_order_number() const { return queue.size(); }

llme::Price llme::PriceLevel::query_price() const { return limited_price; }

bool llme::PriceLevel::insert(const llme::Order &o) {
        std::list<llme::Order>::iterator it =
            std::find_if(queue.begin(), queue.end(), [&o](const llme::Order &order) {
                    return order.query_id() == o.query_id();
            });
        if (it != queue.end())
                return false;
        if (o.query_left().get_quantity() == 0)
                return false;
        if (o.query_direction() != direction || !(o.query_price() == limited_price))
                return false;

        llme::Quantity backup = left_total;
        bool succeeded = backup.try_add(o.query_left());
        if (succeeded) {
                queue.emplace_back(o);
                left_total = backup;
                return true;
        }
        return false;
}

std::optional<llme::OrderId> llme::PriceLevel::front_id() const {
        if (is_empty())
                return std::nullopt;
        return queue.front().query_id();
}
