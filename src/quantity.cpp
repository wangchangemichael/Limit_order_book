#include "llme/quantity.hpp"

llme::Quantity::Quantity(std::uint64_t v) : value(v) {}

std::uint64_t llme::Quantity::get_quantity() const { return value; }

bool llme::Quantity::operator==(const Quantity &rhs) const { return value == rhs.get_quantity(); }

bool llme::Quantity::operator<(const Quantity &rhs) const { return value < rhs.get_quantity(); }

bool llme::Quantity::operator>(const Quantity &rhs) const { return value > rhs.get_quantity(); }