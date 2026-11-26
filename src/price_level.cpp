#include "llme/price_level.hpp"
#include <algorithm>
#include <iterator>
#include <memory>
#include <stdexcept>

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

std::optional<llme::Quantity> llme::PriceLevel::cancel(llme::OrderId oid) {
        std::list<llme::Order>::iterator iter =
            std::find_if(queue.begin(), queue.end(),
                         [&oid](const llme::Order &o) { return o.query_id() == oid; });
        if (iter == queue.end())
                return std::nullopt;

        bool cancel_succeeded = left_total.try_subtract(iter->query_left());
        if (!cancel_succeeded)
                throw std::logic_error("The quantity invariant is not conserved during cancel!");

        llme::Quantity left_copy = iter->query_left();
        queue.erase(iter);
        return left_copy;
}

bool llme::PriceLevel::apply_front_fill(llme::Quantity q) {
        if (is_empty())
                return false;
        llme::Order front = queue.front();
        llme::Quantity left_total_copy = left_total;
        bool order_fill_succeeded = front.apply_fill(q);
        if (!order_fill_succeeded)
                return false;
        bool total_subtract_succeeded = left_total_copy.try_subtract(q);
        if (!total_subtract_succeeded)
                return false;
        if (front.query_left().get_quantity() == 0)
                queue.pop_front();
        else
                queue.front() = front;
        left_total = left_total_copy;
        return true;
}

llme::PriceLevel::OrderHandle::OrderHandle(std::list<llme::Order>::iterator it) : iter(it) {}

std::optional<llme::PriceLevel::OrderHandle>
llme::PriceLevel::insert_with_handle(const llme::Order &o) {
        bool insert_res = insert(o);
        if (!insert_res)
                return std::nullopt;
        std::list<llme::Order>::iterator it = std::prev(queue.end());
        OrderHandle oh{it};
        return oh;
}

llme::OrderId llme::PriceLevel::OrderHandle::id() const { return iter->query_id(); }

llme::Quantity llme::PriceLevel::OrderHandle::left() const { return iter->query_left(); }

llme::Quantity llme::PriceLevel::cancel(llme::PriceLevel::OrderHandle oh) {
        auto iter = oh.iter;
        bool cancel_succeeded = left_total.try_subtract(iter->query_left());
        if (!cancel_succeeded)
                throw std::logic_error("The quantity invariant is not conserved during cancel!");

        llme::Quantity left_copy = iter->query_left();
        queue.erase(iter);
        return left_copy;
}

void llme::PriceLevel::check_invariants() const {
        llme::Quantity recalc_left{0};
        for (const auto &order : queue) {
                if (order.query_price() != limited_price)
                        throw std::logic_error(
                            "rested order price does not match the limit of the book");
                if (order.query_direction() != direction)
                        throw std::logic_error(
                            "rested order direction does not match the direction of the book");
                if (order.query_left().get_quantity() == 0 ||
                    order.query_left() > order.query_total())
                        throw std::logic_error("rested order left quantity invalid");
                bool add_res = recalc_left.try_add(order.query_left());
                if (!add_res)
                        throw std::logic_error("error when checking invariant : left sum failed");
        }
        if (recalc_left != left_total)
                throw std::logic_error("The total left does not match the record");
}

const std::list<llme::Order> &llme::PriceLevel::orders() const { return queue; }

bool llme::PriceLevel::OrderHandle::refers_to(const llme::Order &o) const {
        return std::addressof(*iter) == std::addressof(o);
}