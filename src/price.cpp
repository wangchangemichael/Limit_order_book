#include "llme/price.hpp"

llme::Price::Price(std::int64_t price) : value(price) {}

std::int64_t llme::Price::get_price() const { return this->value; }

std::optional<llme::Price> llme::Price::create_price(std::int64_t price) {
        if (price < 0 || price == 0) {
                return std::nullopt;
        }

        return Price(price);
}

bool llme::Price::operator==(const Price &rhs) const { return rhs.get_price() == get_price(); }

bool llme::Price::operator<(const Price &rhs) const { return get_price() < rhs.get_price(); }

bool llme::Price::operator>(const Price &rhs) const { return get_price() > rhs.get_price(); }
