#include "llme/quantity.hpp"
#include <limits>
llme::Quantity::Quantity(std::uint64_t v) : value(v) {}

std::uint64_t llme::Quantity::get_quantity() const { return value; }

bool llme::Quantity::operator==(const Quantity &rhs) const { return value == rhs.get_quantity(); }

bool llme::Quantity::operator<(const Quantity &rhs) const { return value < rhs.get_quantity(); }

bool llme::Quantity::operator>(const Quantity &rhs) const { return value > rhs.get_quantity(); }

bool llme::Quantity::try_add(const Quantity &rhs) {
        std::uint64_t rhs_quantity = rhs.get_quantity();
        if (value > std::numeric_limits<std::uint64_t>::max() - rhs_quantity)
                return false;
        value += rhs_quantity;
        return true;
}

bool llme::Quantity::try_subtract(const Quantity &rhs) {
        std::uint64_t rhs_quantity = rhs.get_quantity();
        if (value < rhs_quantity)
                return false;
        value -= rhs_quantity;
        return true;
}
