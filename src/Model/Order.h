#pragma once

// 1. 표준 라이브러리
#include <optional>
#include <string>

namespace Model {

// docs/SPEC.md 2.2절 도메인 모델. 순수 데이터 구조체.
struct Order {
    std::string orderId;
    std::string sampleId;
    std::string customerName;
    int quantity = 0;
    std::string status;
    std::string createdAt;
    std::optional<int> actualProductionQty;

    // 재고 부족으로 생산 큐에 등록된 시각(RESERVED->PRODUCING 전이 시각).
    // 즉시 CONFIRMED로 처리된 주문은 값이 없다(docs/features/lazy-production-progress.md).
    std::optional<std::string> productionQueuedAt;

    // 출고 처리(CONFIRMED->RELEASED 전이) 시각. RELEASED로 전환되지 않은
    // 주문은 값이 없다(docs/features/shipment-release.md).
    std::optional<std::string> releasedAt;
};

}  // namespace Model
