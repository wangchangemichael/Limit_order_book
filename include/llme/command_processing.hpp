#ifndef INCLUDE_COMMAND_PROCESSING_HPP
#define INCLUDE_COMMAND_PROCESSING_HPP
#include "llme/events.hpp"
#include "llme/order_book.hpp"
#include "llme/order_command.hpp"
#include <cstdint>
#include <vector>

namespace llme {

std::vector<Event> process_cancel(llme::OrderBook &, const llme::CancelCommand &, std::uint64_t);
}

#endif