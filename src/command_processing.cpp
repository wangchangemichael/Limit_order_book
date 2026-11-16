#include "llme/command_processing.hpp"

#include <optional>

llme::CancelEvent llme::process_cancel(llme::PriceLevel &level, const llme::CancelCommand &cc,
                                       std::uint64_t input_seq) {
        std::optional<llme::Quantity> cancel_res = level.cancel(cc.id);
        if (!cancel_res.has_value())
                return llme::CancelFailure{input_seq, cc.id, llme::Failure::ORDER_NOT_FOUND};
        return llme::CancelSuccess{input_seq, cc.id, *cancel_res};
}