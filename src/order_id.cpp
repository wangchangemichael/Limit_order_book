#include "llme/order_id.hpp"

llme::OrderId::OrderId(std::uint64_t id) : id_data(id) {}

std::uint64_t llme::OrderId::id() const { return id_data; }

bool llme::OrderId::operator==(const OrderId &rhs) const { return rhs.id() == this->id(); }

std::optional<llme::OrderId> llme::OrderId::create_id(std::uint64_t id) {
        if (id == 0)
                return std::nullopt;
        return OrderId(id);
}

