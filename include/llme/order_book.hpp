#ifndef INCLUDE_ORDER_BOOK_HPP
#define INCLUDE_ORDER_BOOK_HPP
#include "llme/events.hpp"
#include "llme/order.hpp"
#include "llme/order_command.hpp"
#include "llme/order_id.hpp"
#include "llme/price.hpp"
#include "llme/price_level.hpp"
#include <cstddef>
#include <cstdint>
#include <functional>
#include <map>
#include <optional>
#include <unordered_map>
#include <unordered_set>
#include <utility>
#include <vector>
namespace llme {

struct OrderLocation {
        llme::Order::Direction direction;
        llme::Price price;
        llme::PriceLevel::OrderHandle handle;
};

struct OrderIdHash {
        std::size_t operator()(const llme::OrderId &) const;
};

struct LevelSnapshot {
        llme::Price price;
        llme::Quantity aggregate_left;
        std::size_t number_of_active_orders;
};

struct BookSnapshot {
        std::vector<LevelSnapshot> bid_snapshot;
        std::vector<LevelSnapshot> ask_snapshot;
};

struct PriceDifference {
        std::int64_t value;
};

class OrderBook {
      public:
        OrderBook() = default;
        OrderBook(const OrderBook &) = delete;
        OrderBook(OrderBook &&) = delete;

        OrderBook &operator=(const OrderBook &) = delete;
        OrderBook &operator=(OrderBook &&) = delete;

        std::optional<llme::Price> best_bid() const;
        std::optional<llme::Price> best_ask() const;

        bool contains(llme::OrderId) const;
        std::optional<llme::Quantity> remaining_quantity(llme::OrderId) const;
        std::vector<Event> cancel(const CancelCommand &, std::uint64_t input_seq);
        std::vector<llme::Event> add_limit(const llme::AddLimitCommand &, std::uint64_t);

        llme::BookSnapshot snapshot(std::size_t depth) const;

        bool is_empty() const;

        std::optional<llme::LevelSnapshot> query_level(llme::Order::Direction, llme::Price) const;

        std::optional<llme::PriceDifference> spread() const;

        void check_invariants() const;

      private:
        std::map<llme::Price, llme::PriceLevel, std::greater<llme::Price>> bid_side;
        std::map<llme::Price, llme::PriceLevel, std::less<llme::Price>> ask_side;
        std::unordered_map<llme::OrderId, llme::OrderLocation, OrderIdHash> order_location_index;
        std::unordered_set<llme::OrderId, OrderIdHash> accepted_id;
        std::uint64_t next_event_seq = 1;
        std::optional<llme::Quantity> cancel_active(llme::OrderId);

        void level_cleaning(llme::Order::Direction direction, llme::Price p);
        std::pair<llme::PriceLevel &, bool> find_or_create_level(llme::Price p,
                                                                 llme::Order::Direction direction);

        bool rest_order(const llme::Order &);

        void append_event(std::vector<llme::Event> &, std::uint64_t, llme::EventPayload);
};

} // namespace llme

#endif