// 1. 대응 헤더
#include "OrderApprovalDecision.h"

// 2. 프로젝트 헤더
#include "Domain/ProductionCalculator.h"
#include "Model/OrderStatus.h"

namespace Controller {

ApprovalOutcome decideApproval(const Model::Order& order, const Model::Sample& sample, const std::string& nowIso8601) {
    ApprovalOutcome outcome;
    outcome.updatedOrder = order;
    outcome.updatedSample = sample;

    if (sample.stockQty >= order.quantity) {
        outcome.updatedOrder.status = Model::OrderStatus::CONFIRMED;
        outcome.updatedSample.stockQty = sample.stockQty - order.quantity;
        return outcome;
    }

    // 재고 부족: Phase 1 공유 순수 함수로 실 생산량을 계산한다(새로 계산식을
    // 만들지 않는다 - docs/PLAN.md Phase 4).
    const Domain::ProductionPlan plan =
        Domain::calculateProductionPlan(order.quantity, sample.stockQty, sample.yield, sample.avgProductionTimeMin);

    outcome.updatedOrder.status = Model::OrderStatus::PRODUCING;
    outcome.updatedOrder.actualProductionQty = plan.actualProductionQty;
    outcome.updatedOrder.productionQueuedAt = nowIso8601;
    // 기존 재고는 이 시점에 모두 소비된 것으로 간주한다(docs/features/order-approval-rejection.md).
    outcome.updatedSample.stockQty = 0;
    return outcome;
}

Model::Order decideRejection(const Model::Order& order) {
    Model::Order rejected = order;
    rejected.status = Model::OrderStatus::REJECTED;
    return rejected;
}

}  // namespace Controller
