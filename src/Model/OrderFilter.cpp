// 1. 대응 헤더
#include "OrderFilter.h"

namespace Model {

std::vector<Order> filterByStatus(const std::vector<Order>& orders, const std::string& status) {
    std::vector<Order> result;
    for (const auto& order : orders) {
        if (order.status == status) {
            result.push_back(order);
        }
    }
    return result;
}

}  // namespace Model
