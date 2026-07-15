// Phase 6: docs/features/shipment-release.md 출고 판정 순수 함수. I/O 의존성이
// 없으므로 mock 없이 실제 Model::Order로 검증한다(docs/SPEC.md ADR-002).
// TDD Red 단계 — 구현 전에 먼저 작성한다.
#include <string>

#include <gtest/gtest.h>

#include "Controller/ShipmentReleaseDecision.h"
#include "Model/Order.h"
#include "Model/OrderStatus.h"

using Controller::decideRelease;

namespace {

Model::Order makeConfirmedOrder(int quantity) {
    Model::Order order;
    order.orderId = "ORD-0042";
    order.sampleId = "SMP-001";
    order.customerName = "SK하이닉스";
    order.quantity = quantity;
    order.status = Model::OrderStatus::CONFIRMED;
    order.createdAt = "2026-07-14T09:00:00";
    return order;
}

}  // namespace

// AC: 출고를 실행하면 해당 주문 상태가 RELEASED로 전환된다.
TEST(ShipmentReleaseDecisionTest, ConfirmedOrderTransitionsToReleased) {
    const Model::Order order = makeConfirmedOrder(/*quantity=*/150);

    const Model::Order released = decideRelease(order, "2026-07-15T09:34:02");

    EXPECT_EQ(released.status, Model::OrderStatus::RELEASED);
}

// AC: 출고 처리 시각이 releasedAt에 기록된다(재실행 후 lazy 활용을 위해 영속화).
TEST(ShipmentReleaseDecisionTest, ReleaseRecordsReleasedAt) {
    const Model::Order order = makeConfirmedOrder(/*quantity=*/150);

    const Model::Order released = decideRelease(order, "2026-07-15T09:34:02");

    ASSERT_TRUE(released.releasedAt.has_value());
    EXPECT_EQ(released.releasedAt.value(), "2026-07-15T09:34:02");
}

// 출고 판정은 주문번호/수량 등 다른 필드를 건드리지 않는다.
TEST(ShipmentReleaseDecisionTest, ReleaseKeepsOtherFieldsUnchanged) {
    const Model::Order order = makeConfirmedOrder(/*quantity=*/150);

    const Model::Order released = decideRelease(order, "2026-07-15T09:34:02");

    EXPECT_EQ(released.orderId, "ORD-0042");
    EXPECT_EQ(released.sampleId, "SMP-001");
    EXPECT_EQ(released.quantity, 150);
}
