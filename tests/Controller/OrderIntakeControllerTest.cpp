// docs/features/order-intake.md Acceptance Criteria 구현. TDD Red 단계 —
// OrderIntakeController.cpp가 구현되기 전에 먼저 작성한다. 시료 ID 검증은
// Phase 1의 실제 SampleRepository/OrderRepository(임시 파일 기반)를 그대로 쓰고,
// 콘솔 입출력만 FakeConsoleIO로 대체한다(docs/SPEC.md ADR-002 — 외부 의존성만 대역).
#include <cstdio>
#include <string>

#include <gtest/gtest.h>

#include "Controller/OrderIntakeController.h"
#include "Model/OrderStatus.h"
#include "Repository/OrderRepository.h"
#include "Repository/SampleRepository.h"
#include "TestSupport/FakeConsoleIO.h"
#include "View/OrderIntakeView.h"

using Controller::OrderIntakeController;
using Repository::OrderRepository;
using Repository::SampleRepository;
using TestSupport::FakeConsoleIO;
using View::OrderIntakeView;

namespace {

constexpr const char* kFixedNow = "2026-04-16T10:00:00";

class OrderIntakeControllerTest : public ::testing::Test {
protected:
    void SetUp() override {
        Model::Sample sample;
        sample.id = "S-003";
        sample.name = "SiC 파워기판-6인치";
        sample.avgProductionTimeMin = 10.0;
        sample.yield = 0.9;
        sample.stockQty = 50;
        SampleRepository seedRepo(samplePath_);
        seedRepo.create(sample);
    }

    void TearDown() override {
        std::remove(samplePath_.c_str());
        std::remove(orderPath_.c_str());
    }

    std::string samplePath_ = "order_intake_controller_test_samples.json";
    std::string orderPath_ = "order_intake_controller_test_orders.json";
};

}  // namespace

// AC: 유효한 시료 ID/고객명/수량으로 접수하면 상태가 RESERVED인 주문이 생성된다.
// 주문번호(ORD-YYYYMMDD-NNNN)와 접수 시각도 자동으로 채번/기록된다.
TEST_F(OrderIntakeControllerTest, ValidIntakeCreatesReservedOrderWithGeneratedOrderIdAndCreatedAt) {
    FakeConsoleIO io;
    OrderIntakeView view(io);
    SampleRepository sampleRepo(samplePath_);
    OrderRepository orderRepo(orderPath_);
    OrderIntakeController controller(view, sampleRepo, orderRepo, [] { return std::string(kFixedNow); });

    io.enqueueInput("S-003");
    io.enqueueInput("삼성전자 파운드리");
    io.enqueueInput("200");
    io.enqueueInput("Y");

    controller.run();

    const auto orders = orderRepo.findAll();
    ASSERT_EQ(orders.size(), 1u);
    EXPECT_EQ(orders[0].sampleId, "S-003");
    EXPECT_EQ(orders[0].customerName, "삼성전자 파운드리");
    EXPECT_EQ(orders[0].quantity, 200);
    EXPECT_EQ(orders[0].status, Model::OrderStatus::RESERVED);
    EXPECT_EQ(orders[0].createdAt, kFixedNow);
    EXPECT_EQ(orders[0].orderId, "ORD-20260416-0001");

    EXPECT_NE(io.allOutput().find("예약 접수 완료"), std::string::npos);
    EXPECT_NE(io.allOutput().find("ORD-20260416-0001"), std::string::npos);
    EXPECT_NE(io.allOutput().find("RESERVED"), std::string::npos);
}

// AC: 존재하지 않는 시료 ID로는 접수가 거부되고 이유가 안내된다.
TEST_F(OrderIntakeControllerTest, NonExistentSampleIdRejectsIntakeAndDoesNotCreateOrder) {
    FakeConsoleIO io;
    OrderIntakeView view(io);
    SampleRepository sampleRepo(samplePath_);
    OrderRepository orderRepo(orderPath_);
    OrderIntakeController controller(view, sampleRepo, orderRepo, [] { return std::string(kFixedNow); });

    io.enqueueInput("S-999");

    controller.run();

    EXPECT_TRUE(orderRepo.findAll().empty());
    EXPECT_NE(io.allOutput().find("존재하지 않는"), std::string::npos);
    EXPECT_NE(io.allOutput().find("S-999"), std::string::npos);
}

// AC: 수량이 0 이하이면 접수가 거부된다.
TEST_F(OrderIntakeControllerTest, ZeroQuantityRejectsIntakeAndDoesNotCreateOrder) {
    FakeConsoleIO io;
    OrderIntakeView view(io);
    SampleRepository sampleRepo(samplePath_);
    OrderRepository orderRepo(orderPath_);
    OrderIntakeController controller(view, sampleRepo, orderRepo, [] { return std::string(kFixedNow); });

    io.enqueueInput("S-003");
    io.enqueueInput("삼성전자 파운드리");
    io.enqueueInput("0");

    controller.run();

    EXPECT_TRUE(orderRepo.findAll().empty());
    EXPECT_NE(io.allOutput().find("1 이상"), std::string::npos);
}

// AC: 수량이 0 이하이면 접수가 거부된다 (음수/비숫자 입력도 동일하게 거부).
TEST_F(OrderIntakeControllerTest, NonNumericQuantityRejectsIntakeAndDoesNotCreateOrder) {
    FakeConsoleIO io;
    OrderIntakeView view(io);
    SampleRepository sampleRepo(samplePath_);
    OrderRepository orderRepo(orderPath_);
    OrderIntakeController controller(view, sampleRepo, orderRepo, [] { return std::string(kFixedNow); });

    io.enqueueInput("S-003");
    io.enqueueInput("삼성전자 파운드리");
    io.enqueueInput("abc");

    controller.run();

    EXPECT_TRUE(orderRepo.findAll().empty());
    EXPECT_NE(io.allOutput().find("1 이상"), std::string::npos);
}

// 사용자가 확인 단계에서 취소(N)하면 주문이 생성되지 않는다.
TEST_F(OrderIntakeControllerTest, CancelledConfirmationDoesNotCreateOrder) {
    FakeConsoleIO io;
    OrderIntakeView view(io);
    SampleRepository sampleRepo(samplePath_);
    OrderRepository orderRepo(orderPath_);
    OrderIntakeController controller(view, sampleRepo, orderRepo, [] { return std::string(kFixedNow); });

    io.enqueueInput("S-003");
    io.enqueueInput("삼성전자 파운드리");
    io.enqueueInput("200");
    io.enqueueInput("N");

    controller.run();

    EXPECT_TRUE(orderRepo.findAll().empty());
    EXPECT_NE(io.allOutput().find("취소"), std::string::npos);
}

// AC: 접수 단계에서는 시료 재고 수량이 변경되지 않는다.
TEST_F(OrderIntakeControllerTest, SuccessfulIntakeDoesNotChangeSampleStockQty) {
    FakeConsoleIO io;
    OrderIntakeView view(io);
    SampleRepository sampleRepo(samplePath_);
    OrderRepository orderRepo(orderPath_);
    OrderIntakeController controller(view, sampleRepo, orderRepo, [] { return std::string(kFixedNow); });

    io.enqueueInput("S-003");
    io.enqueueInput("삼성전자 파운드리");
    io.enqueueInput("200");
    io.enqueueInput("Y");

    controller.run();

    const auto sample = sampleRepo.findById("S-003");
    ASSERT_TRUE(sample.has_value());
    EXPECT_EQ(sample->stockQty, 50);
}

// 같은 날짜에 두 번 접수하면 일련번호가 순차적으로 증가한다(유일성 보장).
TEST_F(OrderIntakeControllerTest, SecondIntakeOnSameDateGetsIncrementedSequenceNumber) {
    FakeConsoleIO io;
    OrderIntakeView view(io);
    SampleRepository sampleRepo(samplePath_);
    OrderRepository orderRepo(orderPath_);
    OrderIntakeController controller(view, sampleRepo, orderRepo, [] { return std::string(kFixedNow); });

    io.enqueueInput("S-003");
    io.enqueueInput("고객A");
    io.enqueueInput("10");
    io.enqueueInput("Y");
    controller.run();

    io.enqueueInput("S-003");
    io.enqueueInput("고객B");
    io.enqueueInput("20");
    io.enqueueInput("Y");
    controller.run();

    const auto orders = orderRepo.findAll();
    ASSERT_EQ(orders.size(), 2u);
    EXPECT_EQ(orders[0].orderId, "ORD-20260416-0001");
    EXPECT_EQ(orders[1].orderId, "ORD-20260416-0002");
}
