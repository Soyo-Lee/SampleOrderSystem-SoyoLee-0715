// Phase 4: docs/features/order-approval-rejection.md 승인/거절 오케스트레이션
// Controller. OrderApprovalDecision(순수 판정)과 OrderApprovalView(화면)를
// Repository(영속화)와 묶어 실제 승인/거절 플로우를 완성한다. TDD Red 단계 —
// 구현 전에 먼저 작성한다. 파일 I/O 자체는 실제 OrderRepository/SampleRepository
// 로 검증한다(docs/SPEC.md ADR-002 - 순수 로직/영속화는 mock 없이 실제 객체로).
#include <cstdio>
#include <string>

#include <gtest/gtest.h>

#include "Controller/OrderApprovalController.h"
#include "Model/OrderStatus.h"
#include "Repository/OrderRepository.h"
#include "Repository/SampleRepository.h"
#include "TestSupport/FakeConsoleIO.h"
#include "View/OrderApprovalView.h"

using Controller::OrderApprovalController;
using Repository::OrderRepository;
using Repository::SampleRepository;
using TestSupport::FakeConsoleIO;
using View::OrderApprovalView;

namespace {

constexpr const char* kFixedNow = "2026-07-15T10:00:00";

class OrderApprovalControllerTest : public ::testing::Test {
protected:
    void SetUp() override {
        std::remove(orderPath_.c_str());
        std::remove(samplePath_.c_str());
    }

    void TearDown() override {
        std::remove(orderPath_.c_str());
        std::remove(samplePath_.c_str());
    }

    Model::Sample makeSample(const std::string& id, int stockQty) const {
        Model::Sample sample;
        sample.id = id;
        sample.name = "SiC 파워기판-6인치";
        sample.avgProductionTimeMin = 60.0;
        sample.yield = 0.88;
        sample.stockQty = stockQty;
        return sample;
    }

    Model::Order makeOrder(const std::string& orderId, const std::string& sampleId, int quantity,
        const std::string& status) const {
        Model::Order order;
        order.orderId = orderId;
        order.sampleId = sampleId;
        order.customerName = "삼성전자 파운드리";
        order.quantity = quantity;
        order.status = status;
        order.createdAt = "2026-07-14T09:00:00";
        return order;
    }

    std::string orderPath_ = "order_approval_controller_test_orders.json";
    std::string samplePath_ = "order_approval_controller_test_samples.json";
};

}  // namespace

// AC: 승인 대기 중인 RESERVED 주문이 없으면 안내만 하고 아무 것도 바꾸지 않는다.
TEST_F(OrderApprovalControllerTest, NoReservedOrdersShowsEmptyMessage) {
    OrderRepository orderRepo(orderPath_);
    SampleRepository sampleRepo(samplePath_);
    FakeConsoleIO io;
    OrderApprovalView view(io);
    OrderApprovalController controller(orderRepo, sampleRepo, view, [] { return std::string(kFixedNow); });

    controller.process();

    EXPECT_NE(io.allOutput().find("승인 대기"), std::string::npos);
}

// AC: 재고가 충분한 주문을 승인하면 재고가 차감되고 상태가 CONFIRMED로 전환되며,
// data/*.json(대응 fixture)에 그대로 저장된다.
TEST_F(OrderApprovalControllerTest, ApprovingSufficientStockOrderPersistsConfirmedAndDeductsStock) {
    OrderRepository orderRepo(orderPath_);
    SampleRepository sampleRepo(samplePath_);
    sampleRepo.create(makeSample("SMP-001", /*stockQty=*/10));
    orderRepo.create(makeOrder("ORD-0043", "SMP-001", /*quantity=*/5, Model::OrderStatus::RESERVED));

    FakeConsoleIO io;
    OrderApprovalView view(io);
    OrderApprovalController controller(orderRepo, sampleRepo, view, [] { return std::string(kFixedNow); });
    io.enqueueInput("1");
    io.enqueueInput("Y");

    controller.process();

    const auto updatedOrder = orderRepo.findById("ORD-0043");
    ASSERT_TRUE(updatedOrder.has_value());
    EXPECT_EQ(updatedOrder->status, Model::OrderStatus::CONFIRMED);

    const auto updatedSample = sampleRepo.findById("SMP-001");
    ASSERT_TRUE(updatedSample.has_value());
    EXPECT_EQ(updatedSample->stockQty, 5);
}

// AC: 재고가 부족한 주문을 승인하면 생산 큐(PRODUCING)로 전환되고 실 생산량 +
// productionQueuedAt이 기록된다(docs/features/lazy-production-progress.md).
TEST_F(OrderApprovalControllerTest, ApprovingInsufficientStockOrderPersistsProducingWithQueuedAt) {
    OrderRepository orderRepo(orderPath_);
    SampleRepository sampleRepo(samplePath_);
    sampleRepo.create(makeSample("SMP-001", /*stockQty=*/30));
    orderRepo.create(makeOrder("ORD-0043", "SMP-001", /*quantity=*/200, Model::OrderStatus::RESERVED));

    FakeConsoleIO io;
    OrderApprovalView view(io);
    OrderApprovalController controller(orderRepo, sampleRepo, view, [] { return std::string(kFixedNow); });
    io.enqueueInput("1");
    io.enqueueInput("Y");

    controller.process();

    const auto updatedOrder = orderRepo.findById("ORD-0043");
    ASSERT_TRUE(updatedOrder.has_value());
    EXPECT_EQ(updatedOrder->status, Model::OrderStatus::PRODUCING);
    ASSERT_TRUE(updatedOrder->actualProductionQty.has_value());
    EXPECT_EQ(updatedOrder->actualProductionQty.value(), 194);
    ASSERT_TRUE(updatedOrder->productionQueuedAt.has_value());
    EXPECT_EQ(updatedOrder->productionQueuedAt.value(), kFixedNow);

    const auto updatedSample = sampleRepo.findById("SMP-001");
    ASSERT_TRUE(updatedSample.has_value());
    EXPECT_EQ(updatedSample->stockQty, 0);
}

// AC: 주문을 거절하면 REJECTED로 전환되고 재고/생산 큐는 변경되지 않는다.
TEST_F(OrderApprovalControllerTest, RejectingOrderPersistsRejectedWithoutTouchingStock) {
    OrderRepository orderRepo(orderPath_);
    SampleRepository sampleRepo(samplePath_);
    sampleRepo.create(makeSample("SMP-001", /*stockQty=*/30));
    orderRepo.create(makeOrder("ORD-0043", "SMP-001", /*quantity=*/200, Model::OrderStatus::RESERVED));

    FakeConsoleIO io;
    OrderApprovalView view(io);
    OrderApprovalController controller(orderRepo, sampleRepo, view, [] { return std::string(kFixedNow); });
    io.enqueueInput("1");
    io.enqueueInput("N");

    controller.process();

    const auto updatedOrder = orderRepo.findById("ORD-0043");
    ASSERT_TRUE(updatedOrder.has_value());
    EXPECT_EQ(updatedOrder->status, Model::OrderStatus::REJECTED);

    const auto updatedSample = sampleRepo.findById("SMP-001");
    ASSERT_TRUE(updatedSample.has_value());
    EXPECT_EQ(updatedSample->stockQty, 30);
}

// AC: RESERVED가 아닌 주문은 승인/거절 대상 목록에 나타나지 않는다 - 목록에서 제외될
// 뿐 아니라, 번호 선택도 화면에 표시된 RESERVED 목록 기준으로만 이뤄진다.
TEST_F(OrderApprovalControllerTest, NonReservedOrdersAreExcludedFromSelectableList) {
    OrderRepository orderRepo(orderPath_);
    SampleRepository sampleRepo(samplePath_);
    sampleRepo.create(makeSample("SMP-001", /*stockQty=*/10));
    orderRepo.create(makeOrder("ORD-ALREADY-CONFIRMED", "SMP-001", 3, Model::OrderStatus::CONFIRMED));
    orderRepo.create(makeOrder("ORD-0043", "SMP-001", 5, Model::OrderStatus::RESERVED));

    FakeConsoleIO io;
    OrderApprovalView view(io);
    OrderApprovalController controller(orderRepo, sampleRepo, view, [] { return std::string(kFixedNow); });
    // 목록에는 RESERVED 한 건만 있어야 하므로 "1"은 ORD-0043을 가리켜야 한다.
    io.enqueueInput("1");
    io.enqueueInput("Y");

    controller.process();

    EXPECT_EQ(io.allOutput().find("ORD-ALREADY-CONFIRMED"), std::string::npos);

    const auto updatedOrder = orderRepo.findById("ORD-0043");
    ASSERT_TRUE(updatedOrder.has_value());
    EXPECT_EQ(updatedOrder->status, Model::OrderStatus::CONFIRMED);

    // CONFIRMED로 이미 처리된 주문은 그대로 유지된다(재승인 불가).
    const auto untouchedOrder = orderRepo.findById("ORD-ALREADY-CONFIRMED");
    ASSERT_TRUE(untouchedOrder.has_value());
    EXPECT_EQ(untouchedOrder->status, Model::OrderStatus::CONFIRMED);
}

// AC: 승인/거절 선택에서 Y/N이 아닌 입력이 들어오면 재입력을 안내하고 다시
// 물어본다(주문을 소실시키지 않는다) - 이후 유효한 입력이 오면 정상 처리한다.
TEST_F(OrderApprovalControllerTest, InvalidDecisionInputRepromptsThenApproves) {
    OrderRepository orderRepo(orderPath_);
    SampleRepository sampleRepo(samplePath_);
    sampleRepo.create(makeSample("SMP-001", /*stockQty=*/10));
    orderRepo.create(makeOrder("ORD-0043", "SMP-001", /*quantity=*/5, Model::OrderStatus::RESERVED));

    FakeConsoleIO io;
    OrderApprovalView view(io);
    OrderApprovalController controller(orderRepo, sampleRepo, view, [] { return std::string(kFixedNow); });
    io.enqueueInput("1");
    io.enqueueInput("");   // 잘못된 입력(Y도 N도 아님)
    io.enqueueInput("z");  // 잘못된 입력
    io.enqueueInput("Y");  // 이후 유효한 입력

    controller.process();

    EXPECT_NE(io.allOutput().find("잘못된"), std::string::npos);

    const auto updatedOrder = orderRepo.findById("ORD-0043");
    ASSERT_TRUE(updatedOrder.has_value());
    EXPECT_EQ(updatedOrder->status, Model::OrderStatus::CONFIRMED);
}

// AC: 재프롬프트 이후 N을 선택하면 정상적으로 거절 처리된다.
TEST_F(OrderApprovalControllerTest, InvalidDecisionInputRepromptsThenRejects) {
    OrderRepository orderRepo(orderPath_);
    SampleRepository sampleRepo(samplePath_);
    sampleRepo.create(makeSample("SMP-001", /*stockQty=*/10));
    orderRepo.create(makeOrder("ORD-0043", "SMP-001", /*quantity=*/5, Model::OrderStatus::RESERVED));

    FakeConsoleIO io;
    OrderApprovalView view(io);
    OrderApprovalController controller(orderRepo, sampleRepo, view, [] { return std::string(kFixedNow); });
    io.enqueueInput("1");
    io.enqueueInput("maybe");  // 잘못된 입력
    io.enqueueInput("N");      // 이후 유효한 거절

    controller.process();

    const auto updatedOrder = orderRepo.findById("ORD-0043");
    ASSERT_TRUE(updatedOrder.has_value());
    EXPECT_EQ(updatedOrder->status, Model::OrderStatus::REJECTED);

    const auto updatedSample = sampleRepo.findById("SMP-001");
    ASSERT_TRUE(updatedSample.has_value());
    EXPECT_EQ(updatedSample->stockQty, 10);
}

// AC: 잘못된 번호를 선택하면 안내만 하고 아무 것도 바꾸지 않는다.
TEST_F(OrderApprovalControllerTest, InvalidSelectionShowsMessageAndChangesNothing) {
    OrderRepository orderRepo(orderPath_);
    SampleRepository sampleRepo(samplePath_);
    sampleRepo.create(makeSample("SMP-001", /*stockQty=*/10));
    orderRepo.create(makeOrder("ORD-0043", "SMP-001", 5, Model::OrderStatus::RESERVED));

    FakeConsoleIO io;
    OrderApprovalView view(io);
    OrderApprovalController controller(orderRepo, sampleRepo, view, [] { return std::string(kFixedNow); });
    io.enqueueInput("99");

    controller.process();

    EXPECT_NE(io.allOutput().find("잘못된"), std::string::npos);

    const auto untouchedOrder = orderRepo.findById("ORD-0043");
    ASSERT_TRUE(untouchedOrder.has_value());
    EXPECT_EQ(untouchedOrder->status, Model::OrderStatus::RESERVED);
}
