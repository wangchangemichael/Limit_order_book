#include "llme/order_book.hpp"
#include "llme/order_command.hpp"

#include <cstdint>
#include <exception>
#include <iostream>
#include <stdexcept>
#include <type_traits>
#include <variant>
#include <vector>

namespace {

const char *direction_name(llme::Order::Direction direction) {
        return direction == llme::Order::Direction::BUY ? "BUY" : "SELL";
}

const char *failure_name(llme::Failure failure) {
        switch (failure) {
        case llme::Failure::ORDER_NOT_FOUND:
                return "ORDER_NOT_FOUND";
        case llme::Failure::ORDER_INVALID_QUANTITY:
                return "ORDER_INVALID_QUANTITY";
        case llme::Failure::ID_IN_HISTORY:
                return "ID_IN_HISTORY";
        }
        throw std::logic_error("Unknown failure");
}

llme::OrderId make_id(std::uint64_t value) {
        auto id = llme::OrderId::create_id(value);
        if (!id.has_value())
                throw std::invalid_argument("Invalid demo order ID");
        return *id;
}

llme::Price make_price(std::int64_t value) {
        auto price = llme::Price::create_price(value);
        if (!price.has_value())
                throw std::invalid_argument("Invalid demo price");
        return *price;
}

void print_command(const llme::OrderCommand &command, std::uint64_t input_seq) {
        std::cout << "\nCOMMAND input_seq=" << input_seq << ' ';

        std::visit(
            [](const auto &value) {
                    using T = std::decay_t<decltype(value)>;

                    if constexpr (std::is_same_v<T, llme::AddLimitCommand>) {
                            std::cout << "ADD_LIMIT"
                                      << " id=" << value.id.id()
                                      << " side=" << direction_name(value.direction)
                                      << " price_ticks=" << value.price.get_price()
                                      << " quantity=" << value.quantity.get_quantity();
                    } else {
                            static_assert(std::is_same_v<T, llme::CancelCommand>);
                            std::cout << "CANCEL id=" << value.id.id();
                    }
            },
            command);

        std::cout << '\n';
}

void print_event(const llme::Event &event) {
        std::cout << "  EVENT input_seq=" << event.input_seq << " event_seq=" << event.event_seq
                  << ' ';

        std::visit(
            [](const auto &value) {
                    using T = std::decay_t<decltype(value)>;

                    if constexpr (std::is_same_v<T, llme::OrderAccepted>) {
                            std::cout
                                << "ACCEPTED"
                                << " id=" << value.order_id.id()
                                << " side=" << direction_name(value.direction)
                                << " price_ticks=" << value.price.get_price()
                                << " original_quantity=" << value.original_quantity.get_quantity();
                    } else if constexpr (std::is_same_v<T, llme::OrderRejected>) {
                            std::cout << "REJECTED"
                                      << " id=" << value.order_id.id()
                                      << " reason=" << failure_name(value.failure);
                    } else if constexpr (std::is_same_v<T, llme::OrderRested>) {
                            std::cout << "RESTED"
                                      << " id=" << value.order_id.id()
                                      << " side=" << direction_name(value.direction)
                                      << " price_ticks=" << value.price.get_price()
                                      << " remaining_quantity="
                                      << value.remaining_quantity.get_quantity();
                    } else if constexpr (std::is_same_v<T, llme::TradeExecuted>) {
                            std::cout
                                << "TRADE"
                                << " aggressor_id=" << value.aggressor_id.id()
                                << " resting_id=" << value.resting_id.id()
                                << " aggressor_side=" << direction_name(value.aggressor_direction)
                                << " price_ticks=" << value.price.get_price()
                                << " quantity=" << value.deal_quantity.get_quantity();
                    } else if constexpr (std::is_same_v<T, llme::CancelSuccess>) {
                            std::cout
                                << "CANCEL_SUCCESS"
                                << " id=" << value.id.id()
                                << " canceled_quantity=" << value.canceled_quantity.get_quantity();
                    } else {
                            static_assert(std::is_same_v<T, llme::CancelFailure>);
                            std::cout << "CANCEL_FAILURE"
                                      << " id=" << value.id.id()
                                      << " reason=" << failure_name(value.reason);
                    }
            },
            event.payload);

        std::cout << '\n';
}

void print_levels(const char *side, const std::vector<llme::LevelSnapshot> &levels) {
        std::cout << side << '\n';

        if (levels.empty()) {
                std::cout << "  empty\n";
                return;
        }

        for (const auto &level : levels) {
                std::cout << "  price_ticks=" << level.price.get_price()
                          << " remaining_quantity=" << level.aggregate_left.get_quantity()
                          << " orders=" << level.number_of_active_orders << '\n';
        }
}

} // namespace

int main() {
        try {
                using Direction = llme::Order::Direction;

                llme::OrderBook book;
                const auto id1 = make_id(1);
                const auto id2 = make_id(2);
                const auto id3 = make_id(3);
                const auto id4 = make_id(4);
                const auto id5 = make_id(5);

                const auto p999 = make_price(999);
                const auto p1000 = make_price(1000);
                const auto p1001 = make_price(1001);
                const auto p1002 = make_price(1002);

                const std::vector<llme::OrderCommand> commands = {
                    llme::AddLimitCommand{id1, p1000, llme::Quantity{30}, Direction::SELL},
                    llme::AddLimitCommand{id2, p1001, llme::Quantity{70}, Direction::SELL},
                    llme::AddLimitCommand{id3, p1001, llme::Quantity{50}, Direction::BUY},
                    llme::AddLimitCommand{id4, p999, llme::Quantity{10}, Direction::BUY},
                    llme::CancelCommand{id2},
                    llme::CancelCommand{id2},
                    llme::AddLimitCommand{id5, p1002, llme::Quantity{40}, Direction::SELL},
                };

                std::cout << "LLME fixed-sequence demo; prices in ticks\n";

                std::uint64_t input_seq = 1;
                std::size_t event_count = 0;

                for (const auto &command : commands) {
                        print_command(command, input_seq);

                        const auto events = std::visit(
                            [&](const auto &value) -> std::vector<llme::Event> {
                                    using T = std::decay_t<decltype(value)>;

                                    if constexpr (std::is_same_v<T, llme::AddLimitCommand>) {
                                            return book.add_limit(value, input_seq);
                                    } else {
                                            static_assert(std::is_same_v<T, llme::CancelCommand>);
                                            return book.cancel(value, input_seq);
                                    }
                            },
                            command);

                        for (const auto &event : events)
                                print_event(event);

                        event_count += events.size();
                        ++input_seq;
                }

                const auto snapshot = book.snapshot(10);
                std::cout << "\nFINAL SNAPSHOT depth_per_side=10\n";
                print_levels("BIDS", snapshot.bid_snapshot);
                print_levels("ASKS", snapshot.ask_snapshot);

                const auto spread = book.spread();
                std::cout << "spread_ticks=";
                if (spread.has_value())
                        std::cout << spread->value;
                else
                        std::cout << "none";

                std::cout << "\ncommands=" << commands.size() << " events=" << event_count << '\n';

                return 0;
        } catch (const std::exception &error) {
                std::cerr << "Demo stopped: " << error.what() << '\n';
                return 1;
        }
}