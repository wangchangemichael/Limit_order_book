#ifndef INCLUDE_ORDER_ID
#define INCLUDE_ORDER_ID

#include <cstdint>
#include <optional>
namespace llme {

class OrderId {
      public:
        static std::optional<OrderId> create_id(std::uint64_t);
        std::uint64_t id() const;
        bool operator==(const OrderId &) const;

      private:
        explicit OrderId(std::uint64_t);
        std::uint64_t id_data;
};

} // namespace llme

#endif