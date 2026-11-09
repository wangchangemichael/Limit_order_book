#ifndef INCLUDE_QUANTITY_HPP
#define INCLUDE_QUANTITY_HPP

#include <cstdint>

namespace llme {

class Quantity {
      public:
        explicit Quantity(std::uint64_t);
        std::uint64_t get_quantity() const;
        bool operator==(const Quantity &) const;
        bool operator<(const Quantity &) const;
        bool operator>(const Quantity &) const;
        bool try_add(const Quantity &);
        bool try_subtract(const Quantity &);

      private:
        std::uint64_t value;
};

} // namespace llme

#endif