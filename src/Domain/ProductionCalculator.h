#pragma once

namespace Domain {

// 승인 시 재고 부족분에 대한 실 생산 계획. Phase 4(승인 시 생산량 확정)와 Phase 5
// (생산 큐 진행 계산)가 공유하는 순수 함수의 출력이다(docs/PLAN.md Phase 1).
struct ProductionPlan {
    int actualProductionQty = 0;
    double totalProductionTimeMin = 0.0;
};

// 주문 수량(quantity)과 현재 재고(stockQty)로부터 부족분(quantity - stockQty)을
// 구해 실 생산량과 총 생산 시간을 계산한다.
//   실 생산량   = ceil(부족분 / yield)               (부족분 <= 0이면 0)
//   총 생산 시간 = avgProductionTimeMin * 실 생산량
// (docs/features/order-approval-rejection.md, docs/features/production-line.md)
//
// Precondition: yield > 0. 그렇지 않으면 std::invalid_argument.
ProductionPlan calculateProductionPlan(int quantity, int stockQty, double yield, double avgProductionTimeMin);

}  // namespace Domain
