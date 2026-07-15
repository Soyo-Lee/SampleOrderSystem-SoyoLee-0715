// Phase 6: docs/features/shipment-release.md 출고 처리 오케스트레이션
// Controller. ShipmentReleaseDecision(순수 판정)과 ShipmentReleaseView(화면)를
// Repository(영속화)와 묶어 실제 출고 플로우를 완성한다. TDD Red 단계 —
// 구현 전에 먼저 작성한다. 파일 I/O 자체는 실제 OrderRepository로 검증한다
// (docs/SPEC.md ADR-002 - 순수 로직/영속화는 mock 없이 실제 객체로).
#include <cstdio>
#include <string>

#include <gtest/gtest.h>

#include "Controller/ShipmentReleaseController.h"
#include "Model/OrderStatus.h"
#include "Repository/OrderRepository.h"
#include "Repository/SampleRepository.h"
#include "TestSupport/FakeConsoleIO.h"
#include "View/ShipmentReleaseView.h"

using Controller::ShipmentReleaseController;
using Repository::OrderRepository;
using Repository::SampleRepository;
using TestSupport::FakeConsoleIO;
using View::ShipmentReleaseView;

namespace {

constexpr const char* kFixedNow = "2026-07-15T09:34:02";

class ShipmentReleaseControllerTest : public ::testing::Test {
protected:
    void SetUp() override {
        std::remove(orderPath_.c_str());
        std::remove(samplePath_.c_str());
    }

    void TearDown() override {
        std::remove(orderPath_.c_str());
        std::remove(samplePath_.c_str());
    }

    Model::Order makeOrder(const std::string& orderId, const std::string& sampleId, int quantity,
        const std::string& status) const {
        Model::Order order;
        order.orderId = orderId;
        order.sampleId = sampleId;
        order.customerName = "SK하이닉스";
        order.quantity = quantity;
        order.status = status;
        order.createdAt = "2026-07-14T09:00:00";
        return order;
    }

    std::string orderPath_ = "shipment_release_controller_test_orders.json";
    std::string samplePath_ = "shipment_release_controller_test_samples.json";
};

}  // namespace

// AC: 출고 대상 주문이 없어도 예외 없이 "출고 가능 주문 없음"을 안내한다.
TEST_F(ShipmentReleaseControllerTest, NoConfirmedOrdersShowsEmptyMessage) {
    OrderRepository orderRepo(orderPath_);
    SampleRepository sampleRepo(samplePath_);
    FakeConsoleIO io;
    ShipmentReleaseView view(io);
    ShipmentReleaseController controller(orderRepo, sampleRepo, view, [] { return std::string(kFixedNow); });

    controller.process();

    EXPECT_NE(io.allOutput().find("출고 가능 주문 없음"), std::string::npos);
}

// AC: CONFIRMED 상태 주문만 출고 대상 목록에 나타나고, 출고를 실행하면 해당
// 주문 상태가 RELEASED로 전환되어 저장된다.
TEST_F(ShipmentReleaseControllerTest, ReleasingConfirmedOrderPersistsReleasedStatus) {
    OrderRepository orderRepo(orderPath_);
    SampleRepository sampleRepo(samplePath_);
    orderRepo.create(makeOrder("ORD-0042", "SMP-001", /*quantity=*/150, Model::OrderStatus::CONFIRMED));

    FakeConsoleIO io;
    ShipmentReleaseView view(io);
    ShipmentReleaseController controller(orderRepo, sampleRepo, view, [] { return std::string(kFixedNow); });
    io.enqueueInput("1");

    controller.process();

    const auto updatedOrder = orderRepo.findById("ORD-0042");
    ASSERT_TRUE(updatedOrder.has_value());
    EXPECT_EQ(updatedOrder->status, Model::OrderStatus::RELEASED);
    ASSERT_TRUE(updatedOrder->releasedAt.has_value());
    EXPECT_EQ(updatedOrder->releasedAt.value(), kFixedNow);
    EXPECT_NE(io.allOutput().find(kFixedNow), std::string::npos);
}

// AC: CONFIRMED가 아닌 주문은 출고 처리 대상이 될 수 없다 - 목록/선택 대상에서
// 완전히 제외된다.
TEST_F(ShipmentReleaseControllerTest, NonConfirmedOrdersAreExcludedFromSelectableList) {
    OrderRepository orderRepo(orderPath_);
    SampleRepository sampleRepo(samplePath_);
    orderRepo.create(makeOrder("ORD-ALREADY-RELEASED", "SMP-001", 30, Model::OrderStatus::RELEASED));
    orderRepo.create(makeOrder("ORD-0042", "SMP-001", 150, Model::OrderStatus::CONFIRMED));

    FakeConsoleIO io;
    ShipmentReleaseView view(io);
    ShipmentReleaseController controller(orderRepo, sampleRepo, view, [] { return std::string(kFixedNow); });
    // 목록에는 CONFIRMED 한 건만 있어야 하므로 "1"은 ORD-0042를 가리켜야 한다.
    io.enqueueInput("1");

    controller.process();

    EXPECT_EQ(io.allOutput().find("ORD-ALREADY-RELEASED"), std::string::npos);

    const auto updatedOrder = orderRepo.findById("ORD-0042");
    ASSERT_TRUE(updatedOrder.has_value());
    EXPECT_EQ(updatedOrder->status, Model::OrderStatus::RELEASED);

    const auto untouchedOrder = orderRepo.findById("ORD-ALREADY-RELEASED");
    ASSERT_TRUE(untouchedOrder.has_value());
    EXPECT_EQ(untouchedOrder->status, Model::OrderStatus::RELEASED);
}

// AC: 잘못된 번호를 선택하면 안내만 하고 아무 것도 바꾸지 않는다.
TEST_F(ShipmentReleaseControllerTest, InvalidSelectionShowsMessageAndChangesNothing) {
    OrderRepository orderRepo(orderPath_);
    SampleRepository sampleRepo(samplePath_);
    orderRepo.create(makeOrder("ORD-0042", "SMP-001", 150, Model::OrderStatus::CONFIRMED));

    FakeConsoleIO io;
    ShipmentReleaseView view(io);
    ShipmentReleaseController controller(orderRepo, sampleRepo, view, [] { return std::string(kFixedNow); });
    io.enqueueInput("99");

    controller.process();

    EXPECT_NE(io.allOutput().find("잘못된"), std::string::npos);

    const auto untouchedOrder = orderRepo.findById("ORD-0042");
    ASSERT_TRUE(untouchedOrder.has_value());
    EXPECT_EQ(untouchedOrder->status, Model::OrderStatus::CONFIRMED);
}
