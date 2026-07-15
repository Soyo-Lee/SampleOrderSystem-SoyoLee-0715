// Phase 6: docs/features/shipment-release.md 출고 처리 메뉴 전용 View.
// TDD Red 단계 — ShipmentReleaseView.h/.cpp가 구현되기 전에 먼저 작성한다.
#include <string>
#include <vector>

#include <gtest/gtest.h>

#include "Model/Order.h"
#include "Model/OrderStatus.h"
#include "Model/Sample.h"
#include "TestSupport/FakeConsoleIO.h"
#include "View/ShipmentReleaseView.h"

using TestSupport::FakeConsoleIO;
using View::ShipmentReleaseView;

namespace {

Model::Order makeOrder(const std::string& orderId, const std::string& sampleId, int quantity, const std::string& status) {
    Model::Order order;
    order.orderId = orderId;
    order.sampleId = sampleId;
    order.customerName = "SK하이닉스";
    order.quantity = quantity;
    order.status = status;
    order.createdAt = "2026-07-14T09:00:00";
    return order;
}

Model::Sample makeSample(const std::string& id, const std::string& name, int stockQty) {
    Model::Sample sample;
    sample.id = id;
    sample.name = name;
    sample.avgProductionTimeMin = 60.0;
    sample.yield = 0.88;
    sample.stockQty = stockQty;
    return sample;
}

}  // namespace

// AC: CONFIRMED 상태 주문만 출고 대상 목록에 나타난다 - View는 전달받은 목록을
// 그대로 표시하므로, 이 테스트는 전달된 CONFIRMED 목록 항목이 화면에 노출되는지만
// 확인한다(필터링 자체는 Controller 책임).
TEST(ShipmentReleaseViewTest, ShowConfirmedOrdersListsOrderIdCustomerSampleAndQuantity) {
    FakeConsoleIO io;
    ShipmentReleaseView view(io);
    const std::vector<Model::Order> orders = { makeOrder("ORD-0042", "SMP-001", 150, Model::OrderStatus::CONFIRMED) };
    const std::vector<Model::Sample> samples = { makeSample("SMP-001", "실리콘 웨이퍼-8인치", 300) };

    view.showConfirmedOrders(orders, samples);

    const std::string& output = io.allOutput();
    EXPECT_NE(output.find("ORD-0042"), std::string::npos);
    EXPECT_NE(output.find("SK하이닉스"), std::string::npos);
    EXPECT_NE(output.find("실리콘 웨이퍼-8인치"), std::string::npos);
    EXPECT_NE(output.find("150"), std::string::npos);
}

// AC: 출고 대상 주문이 없어도 예외 없이 "출고 가능 주문 없음"을 안내한다.
TEST(ShipmentReleaseViewTest, ShowNoConfirmedOrdersMentionsEmptyList) {
    FakeConsoleIO io;
    ShipmentReleaseView view(io);

    view.showNoConfirmedOrders();

    EXPECT_NE(io.allOutput().find("출고 가능 주문 없음"), std::string::npos);
}

TEST(ShipmentReleaseViewTest, PromptOrderSelectionReturnsRawInput) {
    FakeConsoleIO io;
    io.enqueueInput("2");
    ShipmentReleaseView view(io);

    const std::string choice = view.promptOrderSelection();

    EXPECT_EQ(choice, "2");
}

TEST(ShipmentReleaseViewTest, ShowInvalidSelectionMentionsInvalidInput) {
    FakeConsoleIO io;
    ShipmentReleaseView view(io);

    view.showInvalidSelection();

    EXPECT_NE(io.allOutput().find("잘못된"), std::string::npos);
}

// 출고 처리 완료 결과: 주문번호/수량/처리일시/상태 전이를 표시한다
// (docs/features/shipment-release.md 표시 예시 참고).
TEST(ShipmentReleaseViewTest, ShowReleaseResultMentionsOrderIdQuantityAndReleasedAt) {
    FakeConsoleIO io;
    ShipmentReleaseView view(io);

    view.showReleaseResult("ORD-0042", 150, "2026-07-15T09:34:02");

    const std::string& output = io.allOutput();
    EXPECT_NE(output.find("ORD-0042"), std::string::npos);
    EXPECT_NE(output.find("150"), std::string::npos);
    EXPECT_NE(output.find("2026-07-15T09:34:02"), std::string::npos);
    EXPECT_NE(output.find(Model::OrderStatus::RELEASED), std::string::npos);
}
