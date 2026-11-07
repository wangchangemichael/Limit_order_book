#ifndef INCLUDE_PRICE_HPP
#define INCLUDE_PRICE_HPP

#include <cstdint>
#include <optional>

namespace llme {
class Price {
      public:
        bool operator==(const Price &) const;
        bool operator<(const Price &) const;
        bool operator>(const Price &) const;
        static std::optional<Price> create_price(std::int64_t);
        std::int64_t get_price() const;

      private:
        explicit Price(std::int64_t);
        std::int64_t value;
};
} // namespace llme

#endif