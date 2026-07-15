// 반입 출처: Mission1/DataMonitor (src/Aggregator/OrderStatusSummary.h).
// docs/features/monitoring.md Acceptance Criteria: 상태별 주문 건수 집계 (순수 함수).
#pragma once

#include <vector>

#include "Model/Order.h"

namespace Aggregator {

// 유효 주문 상태(RESERVED/CONFIRMED/PRODUCING/RELEASED)별 건수.
struct OrderStatusSummary {
    int reservedCount = 0;
    int confirmedCount = 0;
    int producingCount = 0;
    int releasedCount = 0;
};

// orders를 상태별로 집계한다.
// REJECTED와 알 수 없는 상태 문자열은 무시하고 집계에 포함하지 않는다(예외 없음).
OrderStatusSummary summarizeOrderStatus(const std::vector<Model::Order>& orders);

}  // namespace Aggregator
