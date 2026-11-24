#include "llme/command_processing.hpp"

#include <optional>

std::vector<llme::Event> llme::process_cancel(llme::OrderBook &book, const llme::CancelCommand &cc,
                                              std::uint64_t input_seq) {
        return book.cancel(cc, input_seq);
}