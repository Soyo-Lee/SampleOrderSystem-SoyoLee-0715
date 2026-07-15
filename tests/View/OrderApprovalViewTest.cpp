// Phase 4: docs/features/order-approval-rejection.md 승인/거절 메뉴 전용 View.
// TDD Red 단계 — OrderApprovalView.h/.cpp가 구현되기 전에 먼저 작성한다.
#include <string>
#include <vector>

#include <gtest/gtest.h>

#include "Model/Order.h"
#include "Model/OrderStatus.h"
#include "Model/Sample.h"
#include "TestSupport/FakeConsoleIO.h"
#include "View/OrderApprovalView.h"

using TestSupport::FakeConsoleIO;
using View::OrderApprovalView;

namespace {

Model::Order makeOrder(const std::string& orderId, const std::string& sampleId, int quantity, const std::string& status) {
    Model::Order order;
    order.orderId = orderId;
    order.sampleId = sampleId;
    order.customerName = "삼성전자 파운드리";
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

// AC: RESERVED가 아닌 주문은 승인/거절 대상 목록에 나타나지 않는다 - View는 전달
//받은 목록을 그대로 표시하므로, 이 테스트는 전달된 RESERVED 목록의 항목이 화면에
// 노출되는지만 확인한다(필터링 자체는 Controller 책임).
TEST(OrderApprovalViewTest, ShowReservedOrdersListsOrderIdCustomerAndSampleName) {
    FakeConsoleIO io;
    OrderApprovalView view(io);
    const std::vector<Model::Order> orders = { makeOrder("ORD-0043", "SMP-001", 200, Model::OrderStatus::RESERVED) };
    const std::vector<Model::Sample> samples = { makeSample("SMP-001", "SiC 파워기판-6인치", 30) };

    view.showReservedOrders(orders, samples);

    const std::string& output = io.allOutput();
    EXPECT_NE(output.find("ORD-0043"), std::string::npos);
    EXPECT_NE(output.find("삼성전자 파운드리"), std::string::npos);
    EXPECT_NE(output.find("SiC 파워기판-6인치"), std::string::npos);
}

TEST(OrderApprovalViewTest, ShowNoReservedOrdersMentionsEmptyList) {
    FakeConsoleIO io;
    OrderApprovalView view(io);

    view.showNoReservedOrders();

    EXPECT_NE(io.allOutput().find("승인 대기"), std::string::npos);
}

TEST(OrderApprovalViewTest, PromptOrderSelectionReturnsRawInput) {
    FakeConsoleIO io;
    io.enqueueInput("3");
    OrderApprovalView view(io);

    const std::string choice = view.promptOrderSelection();

    EXPECT_EQ(choice, "3");
}

TEST(OrderApprovalViewTest, ShowInvalidSelectionMentionsInvalidInput) {
    FakeConsoleIO io;
    OrderApprovalView view(io);

    view.showInvalidSelection();

    EXPECT_NE(io.allOutput().find("잘못된"), std::string::npos);
}

// AC: 승인/거절 선택 단계에서 Y/N이 아닌 입력이 들어오면 재입력을 안내한다.
TEST(OrderApprovalViewTest, ShowInvalidDecisionMentionsInvalidInput) {
    FakeConsoleIO io;
    OrderApprovalView view(io);

    view.showInvalidDecision();

    EXPECT_NE(io.allOutput().find("잘못된"), std::string::npos);
}

// AC: 재고가 부족한 주문 승인 시 부족분/실 생산량/총 생산 시간을 안내한다.
TEST(OrderApprovalViewTest, ShowInsufficientStockMentionsShortageAndProductionPlan) {
    FakeConsoleIO io;
    OrderApprovalView view(io);

    view.showInsufficientStock({/*sampleName=*/"SiC 파워기판-6인치", /*stockQty=*/30, /*quantity=*/200,
        /*shortageQty=*/170, /*actualProductionQty=*/194, /*totalProductionTimeMin=*/165.0});

    const std::string& output = io.allOutput();
    EXPECT_NE(output.find("30"), std::string::npos);
    EXPECT_NE(output.find("170"), std::string::npos);
    EXPECT_NE(output.find("194"), std::string::npos);
}

TEST(OrderApprovalViewTest, ShowSufficientStockMentionsStockAndQuantity) {
    FakeConsoleIO io;
    OrderApprovalView view(io);

    view.showSufficientStock(/*sampleName=*/"SiC 파워기판-6인치", /*stockQty=*/30, /*quantity=*/5);

    const std::string& output = io.allOutput();
    EXPECT_NE(output.find("30"), std::string::npos);
    EXPECT_NE(output.find("5"), std::string::npos);
}

TEST(OrderApprovalViewTest, PromptApproveOrRejectReturnsRawInput) {
    FakeConsoleIO io;
    io.enqueueInput("Y");
    OrderApprovalView view(io);

    const std::string choice = view.promptApproveOrReject();

    EXPECT_EQ(choice, "Y");
}

TEST(OrderApprovalViewTest, ShowConfirmedResultMentionsOrderIdAndConfirmed) {
    FakeConsoleIO io;
    OrderApprovalView view(io);

    view.showConfirmedResult("ORD-0043");

    const std::string& output = io.allOutput();
    EXPECT_NE(output.find("ORD-0043"), std::string::npos);
    EXPECT_NE(output.find(Model::OrderStatus::CONFIRMED), std::string::npos);
}

TEST(OrderApprovalViewTest, ShowProducingResultMentionsOrderIdAndProducingAndQty) {
    FakeConsoleIO io;
    OrderApprovalView view(io);

    view.showProducingResult("ORD-0043", 194);

    const std::string& output = io.allOutput();
    EXPECT_NE(output.find("ORD-0043"), std::string::npos);
    EXPECT_NE(output.find(Model::OrderStatus::PRODUCING), std::string::npos);
    EXPECT_NE(output.find("194"), std::string::npos);
}

TEST(OrderApprovalViewTest, ShowRejectedResultMentionsOrderIdAndRejected) {
    FakeConsoleIO io;
    OrderApprovalView view(io);

    view.showRejectedResult("ORD-0043");

    const std::string& output = io.allOutput();
    EXPECT_NE(output.find("ORD-0043"), std::string::npos);
    EXPECT_NE(output.find(Model::OrderStatus::REJECTED), std::string::npos);
}
