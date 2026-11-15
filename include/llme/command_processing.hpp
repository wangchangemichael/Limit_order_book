#ifndef INCLUDE_COMMAND_PROCESSING_HPP
#define INCLUDE_COMMAND_PROCESSING_HPP
#include "llme/price_level.hpp"
#include "llme/events.hpp"
#include "llme/order_command.hpp"
#include <cstdint>

namespace llme{

llme::CancelEvent process_cancel(llme::PriceLevel&, const llme::CancelCommand&, std::uint64_t);
}

    

#endif