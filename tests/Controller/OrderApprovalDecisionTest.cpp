// Phase 4: docs/features/order-approval-rejection.md 승인/거절 판정 순수 함수.
// I/O 의존성이 없으므로 mock 없이 실제 Model::Order/Model::Sample로 검증한다
// (docs/SPEC.md ADR-002). TDD Red 단계 — 구현 전에 먼저 작성한다.
#include <string>

#include <gtest/gtest.h>

#include "Controller/OrderApprovalDecision.h"
#include "Model/Order.h"
#include "Model/OrderStatus.h"
#include "Model/Sample.h"

using Controller::decideApproval;
using Controller::decideRejection;

namespace {

Model::Order makeReservedOrder(int quantity) {
    Model::Order order;
    order.orderId = "ORD-0043";
    order.sampleId = "SMP-001";
    order.customerName = "삼성전자 파운드리";
    order.quantity = quantity;
    order.status = Model::OrderStatus::RESERVED;
    order.createdAt = "2026-07-14T09:00:00";
    return order;
}

Model::Sample makeSample(int stockQty) {
    Model::Sample sample;
    sample.id = "SMP-001";
    sample.name = "SiC 파워기판-6인치";
    sample.avgProductionTimeMin = 60.0;
    sample.yield = 0.88;
    sample.stockQty = stockQty;
    return sample;
}

}  // namespace

// AC: 재고가 충분한 주문을 승인하면 재고가 차감되고 상태가 CONFIRMED로 전환된다.
TEST(OrderApprovalDecisionTest, SufficientStockTransitionsToConfirmedAndDeductsStock) {
    const Model::Order order = makeReservedOrder(/*quantity=*/5);
    const Model::Sample sample = makeSample(/*stockQty=*/10);

    const Controller::ApprovalOutcome outcome = decideApproval(order, sample, "2026-07-15T10:00:00");

    EXPECT_EQ(outcome.updatedOrder.status, Model::OrderStatus::CONFIRMED);
    EXPECT_EQ(outcome.updatedSample.stockQty, 5);
    EXPECT_FALSE(outcome.updatedOrder.productionQueuedAt.has_value());
    EXPECT_FALSE(outcome.updatedOrder.actualProductionQty.has_value());
}

// AC: 재고가 정확히 수량과 같아도(부족분 0) 충분한 것으로 취급해 CONFIRMED.
TEST(OrderApprovalDecisionTest, StockExactlyMatchingQuantityTransitionsToConfirmed) {
    const Model::Order order = makeReservedOrder(/*quantity=*/10);
    const Model::Sample sample = makeSample(/*stockQty=*/10);

    const Controller::ApprovalOutcome outcome = decideApproval(order, sample, "2026-07-15T10:00:00");

    EXPECT_EQ(outcome.updatedOrder.status, Model::OrderStatus::CONFIRMED);
    EXPECT_EQ(outcome.updatedSample.stockQty, 0);
}

// AC: 재고가 부족한 주문을 승인하면 생산 큐에 등록되고 상태가 PRODUCING으로
// 전환되며, 실 생산량이 ceil(부족분 / yield)로 계산된다.
TEST(OrderApprovalDecisionTest, InsufficientStockTransitionsToProducingWithCalculatedQty) {
    // 부족분 170, yield 0.88 -> ceil(170/0.88) = 194
    const Model::Order order = makeReservedOrder(/*quantity=*/200);
    const Model::Sample sample = makeSample(/*stockQty=*/30);

    const Controller::ApprovalOutcome outcome = decideApproval(order, sample, "2026-07-15T10:00:00");

    EXPECT_EQ(outcome.updatedOrder.status, Model::OrderStatus::PRODUCING);
    ASSERT_TRUE(outcome.updatedOrder.actualProductionQty.has_value());
    EXPECT_EQ(outcome.updatedOrder.actualProductionQty.value(), 194);
}

// AC(lazy-production-progress.md): PRODUCING 전환 시 productionQueuedAt이 주입된
// "현재 시각"으로 기록된다.
TEST(OrderApprovalDecisionTest, InsufficientStockRecordsProductionQueuedAtFromInjectedNow) {
    const Model::Order order = makeReservedOrder(/*quantity=*/200);
    const Model::Sample sample = makeSample(/*stockQty=*/30);

    const Controller::ApprovalOutcome outcome = decideApproval(order, sample, "2026-07-15T10:00:00");

    ASSERT_TRUE(outcome.updatedOrder.productionQueuedAt.has_value());
    EXPECT_EQ(outcome.updatedOrder.productionQueuedAt.value(), "2026-07-15T10:00:00");
}

// 재고 부족 승인 시 기존 재고는 이 시점에 모두 소비된 것으로 간주해 0으로 만든다.
TEST(OrderApprovalDecisionTest, InsufficientStockZeroesOutExistingStock) {
    const Model::Order order = makeReservedOrder(/*quantity=*/200);
    const Model::Sample sample = makeSample(/*stockQty=*/30);

    const Controller::ApprovalOutcome outcome = decideApproval(order, sample, "2026-07-15T10:00:00");

    EXPECT_EQ(outcome.updatedSample.stockQty, 0);
}

// AC: 주문을 거절하면 상태가 REJECTED로 전환되고 재고/생산 큐는 변경되지 않는다.
TEST(OrderApprovalDecisionTest, RejectionTransitionsToRejectedWithoutTouchingOtherFields) {
    const Model::Order order = makeReservedOrder(/*quantity=*/200);

    const Model::Order rejected = decideRejection(order);

    EXPECT_EQ(rejected.status, Model::OrderStatus::REJECTED);
    EXPECT_EQ(rejected.quantity, 200);
    EXPECT_FALSE(rejected.productionQueuedAt.has_value());
    EXPECT_FALSE(rejected.actualProductionQty.has_value());
}
