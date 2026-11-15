#include "llme/order_command.hpp"

llme::OrderId llme::CommandIdReader::operator()(const AddLimitCommand &alc) const { return alc.id; }

llme::OrderId llme::CommandIdReader::operator()(const CancelCommand &cc) const { return cc.id; }