// 반입 출처: Mission1/DataMonitor (src/Aggregator/OrderStatusSummary.cpp).
#include "OrderStatusSummary.h"

namespace Aggregator {

OrderStatusSummary summarizeOrderStatus(const std::vector<Model::Order>& orders) {
    OrderStatusSummary summary;

    for (const auto& order : orders) {
        if (order.status == "RESERVED") {
            ++summary.reservedCount;
        } else if (order.status == "CONFIRMED") {
            ++summary.confirmedCount;
        } else if (order.status == "PRODUCING") {
            ++summary.producingCount;
        } else if (order.status == "RELEASED") {
            ++summary.releasedCount;
        }
        // REJECTED 및 알 수 없는 상태는 정상 흐름 밖이므로 집계에서 제외한다.
    }

    return summary;
}

}  // namespace Aggregator
