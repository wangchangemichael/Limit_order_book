#include "llme/order_book.hpp"
#include <cstdint>
#include <limits>
#include <list>
#include <stdexcept>

std::size_t llme::OrderIdHash::operator()(const llme::OrderId &orderid) const {
        return std::hash<std::uint64_t>{}(orderid.id());
}

std::optional<llme::Price> llme::OrderBook::best_bid() const {
        if (bid_side.empty())
                return std::nullopt;
        return bid_side.begin()->first;
}

std::optional<llme::Price> llme::OrderBook::best_ask() const {
        if (ask_side.empty())
                return std::nullopt;
        return ask_side.begin()->first;
}

std::pair<llme::PriceLevel &, bool>
llme::OrderBook::find_or_create_level(llme::Price p, llme::Order::Direction direction) {
        if (direction == llme::Order::Direction::BUY) {
                auto [it, created] = bid_side.try_emplace(p, p, direction);
                return std::pair<llme::PriceLevel &, bool>(it->second, created);
        } else {
                auto [it, created] = ask_side.try_emplace(p, p, direction);
                return std::pair<llme::PriceLevel &, bool>(it->second, created);
        }
}

void llme::OrderBook::level_cleaning(llme::Order::Direction direction, llme::Price p) {

        if (direction == llme::Order::Direction::BUY) {
                auto iter = bid_side.find(p);
                if (iter == bid_side.end())
                        throw std::logic_error(
                            "Can't find Order with corresponding direction and price!");
                if (!(iter->second.is_empty()))
                        throw std::logic_error("Deleting level while it is not empty!");
                bid_side.erase(iter);
        } else {
                auto iter = ask_side.find(p);
                if (iter == ask_side.end())
                        throw std::logic_error(
                            "Can't find Order with corresponding direction and price!");
                if (!(iter->second.is_empty()))
                        throw std::logic_error("Deleting level while it is not empty!");
                ask_side.erase(iter);
        }
}

bool llme::OrderBook::rest_order(const llme::Order &order) {
        if (order.query_left().get_quantity() == 0)
                return false;
        llme::Price p = order.query_price();
        llme::Order::Direction direction = order.query_direction();

        auto [level, created] = find_or_create_level(p, direction);
        std::optional<llme::PriceLevel::OrderHandle> handle;
        try {
                handle = level.insert_with_handle(order);
        } catch (...) {
                if (created)
                        level_cleaning(direction, p);
                throw;
        }

        if (!handle.has_value()) {
                if (created)
                        level_cleaning(direction, p);
                return false;
        }

        OrderLocation location{direction, p, *handle};
        llme::OrderId id = order.query_id();

        bool emplaced;
        try {

                auto res = order_location_index.try_emplace(id, location);
                emplaced = res.second;
        } catch (...) {
                level.cancel(*handle);
                if (created)
                        level_cleaning(direction, p);
                throw;
        }

        if (!emplaced) {
                level.cancel(*handle);
                if (created)
                        level_cleaning(direction, p);
                return false;
        }
        return true;
}

bool llme::OrderBook::contains(llme::OrderId order_id) const {
        auto iter = order_location_index.find(order_id);
        if (iter == order_location_index.end())
                return false;
        return true;
}

std::optional<llme::Quantity> llme::OrderBook::remaining_quantity(llme::OrderId order_id) const {

        auto iter = order_location_index.find(order_id);
        if (iter == order_location_index.end())
                return std::nullopt;

        llme::OrderLocation location = iter->second;

        return location.handle.left();
}

std::optional<llme::Quantity> llme::OrderBook::cancel_active(llme::OrderId order_id) {
        auto index_iter = order_location_index.find(order_id);
        if (index_iter == order_location_index.end())
                return std::nullopt;
        llme::OrderLocation location = index_iter->second;
        llme::PriceLevel::OrderHandle handle = location.handle;
        llme::Order::Direction direction = location.direction;
        llme::Price p = location.price;
        llme::PriceLevel *level_ptr;
        if (direction == llme::Order::Direction::BUY) {
                auto level_iter = bid_side.find(p);
                if (level_iter == bid_side.end())
                        throw std::logic_error("Id present in index but not in side");
                level_ptr = &(level_iter->second);
        } else {

                auto level_iter = ask_side.find(p);
                if (level_iter == ask_side.end())
                        throw std::logic_error("Id present in index but not in side");
                level_ptr = &(level_iter->second);
        }

        llme::Quantity cancel_res = level_ptr->cancel(handle);
        order_location_index.erase(order_id);
        if (level_ptr->is_empty()) {
                level_cleaning(direction, p);
        }
        return cancel_res;
}

std::vector<llme::Event> llme::OrderBook::cancel(const llme::CancelCommand &cc,
                                                 std::uint64_t input_seq) {
        std::vector<llme::Event> event_res;
        llme::OrderId order_id = cc.id;
        auto cancel_res = cancel_active(order_id);
        if (!cancel_res.has_value()) {
                append_event(event_res, input_seq,
                             llme::CancelFailure{order_id, llme::Failure::ORDER_NOT_FOUND});
        } else {
                append_event(event_res, input_seq, llme::CancelSuccess{order_id, *cancel_res});
        }

#ifndef NDEBUG
        check_invariants();
#endif

        return event_res;
}

void llme::OrderBook::append_event(std::vector<llme::Event> &event_vec, std::uint64_t input_seq,
                                   llme::EventPayload payload) {
        if (next_event_seq == std::numeric_limits<std::uint64_t>::max())
                throw std::overflow_error("event_seq exceedes uint64_t maximum!");
        event_vec.emplace_back(input_seq, next_event_seq, payload);
        ++next_event_seq;
}

std::vector<llme::Event>
llme::OrderBook::add_limit(const llme::AddLimitCommand &add_command,
                           std::uint64_t input_seq) { // not whole rollback while failed I might
                                                      // edit it to whole rollback in the future
        std::vector<llme::Event> events;

        if (add_command.quantity.get_quantity() > 1000000 ||
            add_command.quantity.get_quantity() == 0) {
                append_event(
                    events, input_seq,
                    llme::OrderRejected{add_command.id, llme::Failure::ORDER_INVALID_QUANTITY});
#ifndef NDEBUG
                check_invariants();
#endif
                return events;
        }

        auto iter = accepted_id.find(add_command.id);
        if (iter != accepted_id.end()) {
                append_event(events, input_seq,
                             llme::OrderRejected{add_command.id, llme::Failure::ID_IN_HISTORY});
#ifndef NDEBUG
                check_invariants();
#endif
                return events;
        }

        std::optional<llme::Order> order = llme::Order::create_order(
            add_command.id, add_command.quantity, add_command.price, add_command.direction);
        if (!order.has_value())
                throw std::logic_error("Order::create_order fails");
        append_event(events, input_seq,
                     llme::OrderAccepted{add_command.id, add_command.direction, add_command.price,
                                         add_command.quantity});
        if (order->query_direction() == llme::Order::Direction::BUY) {
                while (order->query_left().get_quantity() > 0) {
                        auto best_price = best_ask();
                        if (best_price.has_value()) {
                                llme::Price limited_price = order->query_price();
                                if ((limited_price > *best_price) ||
                                    (limited_price == *best_price)) {
                                        llme::PriceLevel *level_ptr = &(ask_side.begin()->second);
                                        auto rest_id = level_ptr->front_id();
                                        if (!rest_id.has_value())
                                                throw std::logic_error(
                                                    "The Mathicing id is not found");
                                        auto rest_left = remaining_quantity(*rest_id);
                                        if (!rest_left.has_value())
                                                throw std::logic_error("The front rest order lack "
                                                                       "active index record");
                                        llme::Quantity aggressor_left = order->query_left();
                                        llme::Quantity to_fill = aggressor_left < *rest_left
                                                                     ? aggressor_left
                                                                     : *rest_left;
                                        llme::Order order_copy = *order;
                                        bool order_fill_res = order_copy.apply_fill(to_fill);
                                        if (!order_fill_res)
                                                throw std::logic_error("Order fill failed!");
                                        bool level_fill_res = level_ptr->apply_front_fill(to_fill);
                                        if (!level_fill_res)
                                                throw std::logic_error("Level fill failed!");
                                        if (to_fill == *rest_left) {
                                                order_location_index.erase(*rest_id);
                                        }
                                        if (level_ptr->is_empty())
                                                level_cleaning(llme::Order::Direction::SELL,
                                                               *best_price);
                                        *order = order_copy;
                                        append_event(events, input_seq,
                                                     llme::TradeExecuted{add_command.id, *rest_id,
                                                                         *best_price, to_fill,
                                                                         add_command.direction});
                                } else {
                                        break;
                                }
                        } else {
                                break;
                        }
                }

        } else {
                while (order->query_left().get_quantity() > 0) {
                        auto best_price = best_bid();
                        if (best_price.has_value()) {
                                llme::Price limited_price = order->query_price();
                                if ((limited_price < *best_price) ||
                                    (order->query_price() == *best_price)) {
                                        llme::PriceLevel *level_ptr = &(bid_side.begin()->second);
                                        auto rest_id = level_ptr->front_id();
                                        if (!rest_id.has_value())
                                                throw std::logic_error(
                                                    "The Mathicing id is not found");
                                        auto rest_left = remaining_quantity(*rest_id);
                                        if (!rest_left.has_value())
                                                throw std::logic_error("The front rest order lack "
                                                                       "active index record");
                                        llme::Quantity aggressor_left = order->query_left();
                                        llme::Quantity to_fill = aggressor_left < *rest_left
                                                                     ? aggressor_left
                                                                     : *rest_left;
                                        llme::Order order_copy = *order;
                                        bool order_fill_res = order_copy.apply_fill(to_fill);
                                        if (!order_fill_res)
                                                throw std::logic_error("Order fill failed!");
                                        bool level_fill_res = level_ptr->apply_front_fill(to_fill);
                                        if (!level_fill_res)
                                                throw std::logic_error("Level fill failed!");
                                        if (to_fill == *rest_left) {
                                                order_location_index.erase(*rest_id);
                                        }
                                        if (level_ptr->is_empty())
                                                level_cleaning(llme::Order::Direction::BUY,
                                                               *best_price);
                                        *order = order_copy;
                                        append_event(events, input_seq,
                                                     llme::TradeExecuted{add_command.id, *rest_id,
                                                                         *best_price, to_fill,
                                                                         add_command.direction});
                                } else {
                                        break;
                                }
                        } else {
                                break;
                        }
                }
        }
        if (order->query_left().get_quantity() > 0) {
                bool rest_res = rest_order(*order);
                if (!rest_res)
                        throw std::logic_error("Order failed to be rested!");
                append_event(events, input_seq,
                             llme::OrderRested{add_command.id, add_command.direction,
                                               add_command.price, order->query_left()});
        }
        auto [history_iter, created] = accepted_id.emplace(add_command.id);
        if (!created)
                throw std::logic_error("History adding failed");

#ifndef NDEBUG
        check_invariants();
#endif
        return events;
}

bool llme::OrderBook::is_empty() const { return order_location_index.empty(); }

llme::BookSnapshot llme::OrderBook::snapshot(std::size_t depth) const {
        BookSnapshot bookss{};
        if (depth == 0)
                return bookss;
        if (is_empty())
                return bookss;
        std::size_t actual_bid_depth = depth < bid_side.size() ? depth : bid_side.size();
        std::size_t actual_ask_depth = depth < ask_side.size() ? depth : ask_side.size();
        auto bid_level_iter = bid_side.begin();
        for (std::size_t i = 0; i < actual_bid_depth; ++i, ++bid_level_iter) {
                bookss.bid_snapshot.emplace_back(bid_level_iter->first,
                                                 bid_level_iter->second.query_left(),
                                                 bid_level_iter->second.query_order_number());
        }

        auto ask_level_iter = ask_side.begin();
        for (std::size_t i = 0; i < actual_ask_depth; ++i, ++ask_level_iter) {
                bookss.ask_snapshot.emplace_back(ask_level_iter->first,
                                                 ask_level_iter->second.query_left(),
                                                 ask_level_iter->second.query_order_number());
        }
        return bookss;
};

std::optional<llme::LevelSnapshot> llme::OrderBook::query_level(llme::Order::Direction direction,
                                                                llme::Price price) const {
        if (direction == llme::Order::Direction::BUY) {
                auto bid_iter = bid_side.find(price);
                if (bid_iter == bid_side.end())
                        return std::nullopt;
                return llme::LevelSnapshot{price, bid_iter->second.query_left(),
                                           bid_iter->second.query_order_number()};
        } else {
                auto ask_iter = ask_side.find(price);
                if (ask_iter == ask_side.end())
                        return std::nullopt;
                return llme::LevelSnapshot{price, ask_iter->second.query_left(),
                                           ask_iter->second.query_order_number()};
        }
}

std::optional<llme::PriceDifference> llme::OrderBook::spread() const {
        auto bid = best_bid();
        auto ask = best_ask();
        if (!bid.has_value() || !ask.has_value()) {
                return std::nullopt;
        }

        return llme::PriceDifference{ask->get_price() - bid->get_price()};
}

void llme::OrderBook::check_invariants() const {
        std::size_t total{0};
        std::unordered_set<llme::OrderId, llme::OrderIdHash> seen;
        for (const auto &bid_pair : bid_side) {
                bid_pair.second.check_invariants();
                if (bid_pair.second.is_empty())
                        throw std::logic_error("Some price-level is empty in OrderBook");
                if (!(bid_pair.first == bid_pair.second.query_price()))
                        throw std::logic_error(
                            "The price of the level does not match its key in OrderBook's mapping");
                if (bid_pair.second.query_direction() != llme::Order::Direction::BUY)
                        throw std::logic_error("direction mismatch: should be buy");
                if (total >
                    std::numeric_limits<std::size_t>::max() - bid_pair.second.query_order_number())
                        throw std::logic_error("The number of records exceeds allowed limit");
                total += bid_pair.second.query_order_number();
                const std::list<llme::Order> &level_queue = bid_pair.second.orders();
                for (const auto &order : level_queue) {
                        if (!seen.insert(order.query_id()).second) {
                                throw std::logic_error("Duplicated Id in OrderBook record");
                        }
                        auto index_iter = order_location_index.find(order.query_id());
                        if (index_iter == order_location_index.end())
                                throw std::logic_error("Record not in active order");
                        if (index_iter->second.direction != llme::Order::Direction::BUY)
                                throw std::logic_error("Direction Mismatch");
                        if (index_iter->second.price != order.query_price())
                                throw std::logic_error("Price Level mismatch");
                        if (accepted_id.find(order.query_id()) == accepted_id.end())
                                throw std::logic_error("Order Id not in accepted id");
                        if (!index_iter->second.handle.refers_to(order))
                                throw std::logic_error("the record in active order is not the same "
                                                       "object as in mapping");
                }
        }

        for (const auto &ask_pair : ask_side) {
                ask_pair.second.check_invariants();
                if (ask_pair.second.is_empty())
                        throw std::logic_error("Some price-level is empty in OrderBook");
                if (!(ask_pair.first == ask_pair.second.query_price()))
                        throw std::logic_error(
                            "The price of the level does not match its key in OrderBook's mapping");
                if (ask_pair.second.query_direction() != llme::Order::Direction::SELL)
                        throw std::logic_error("direction mismatch: should be sell");

                if (total >
                    std::numeric_limits<std::size_t>::max() - ask_pair.second.query_order_number())
                        throw std::logic_error("The number of records exceeds allowed limit");
                total += ask_pair.second.query_order_number();
                const std::list<llme::Order> &level_queue = ask_pair.second.orders();
                for (const auto &order : level_queue) {
                        if (!seen.insert(order.query_id()).second) {
                                throw std::logic_error("Duplicated Id in OrderBook record");
                        }
                        auto index_iter = order_location_index.find(order.query_id());
                        if (index_iter == order_location_index.end())
                                throw std::logic_error("Record not in active order");
                        if (index_iter->second.direction != llme::Order::Direction::SELL)
                                throw std::logic_error("Direction Mismatch");
                        if (index_iter->second.price != order.query_price())
                                throw std::logic_error("Price Level mismatch");
                        if (accepted_id.find(order.query_id()) == accepted_id.end())
                                throw std::logic_error("Order Id not in accepted id");
                        if (!index_iter->second.handle.refers_to(order))
                                throw std::logic_error("the record in active order is not the same "
                                                       "object as in mapping");
                }
        }

        if (total != order_location_index.size())
                throw std::logic_error(
                    "Number of record orders does not match that of active orders");
        auto bid_best = best_bid();
        auto ask_best = best_ask();
        if (bid_best.has_value() && ask_best.has_value()) {
                if (bid_best->get_price() >= ask_best->get_price())
                        throw std::logic_error("best bid exceedes best ask");
        }

        for (const auto &active_pair : order_location_index) {

                if (accepted_id.find(active_pair.first) == accepted_id.end()) {
                        throw std::logic_error("active order not in accepted history");
                }

                llme::OrderLocation location = active_pair.second;
                llme::Order::Direction d = location.direction;
                llme::Price p = location.price;
                if (d == llme::Order::Direction::BUY) {
                        auto pl = bid_side.find(p);
                        if (pl == bid_side.end())
                                throw std::logic_error(
                                    "The record in active order does not present in mapping");
                } else {
                        auto pl = ask_side.find(p);
                        if (pl == ask_side.end())
                                throw std::logic_error(
                                    "The record in active order does not present in mapping");
                }
        }
}