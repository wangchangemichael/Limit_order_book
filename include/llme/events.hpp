#ifndef INCLUDE_EVENTS_HPP
#define INCLUDE_EVENTS_HPP

#include "llme/quantity.hpp"
#include "llme/order_id.hpp"
#include <cstdint>
#include <variant>

namespace llme{

    enum struct Failure{
        ORDER_NOT_FOUND
    };
    struct CancelSuccess
    {
        std::uint64_t input_seq;
        llme::OrderId id;
        llme::Quantity canceled_quantity;
    };

    struct CancelFailure
    {
        std::uint64_t input_seq;
        llme::OrderId id;
        Failure reason;
    };

    using CancelEvent = std::variant<CancelSuccess, CancelFailure>;
}

#endif