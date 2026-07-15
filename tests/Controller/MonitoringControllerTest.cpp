// Phase 7: docs/features/monitoring.md 모니터링 오케스트레이션 Controller. TDD
// Red 단계 — 구현 전에 먼저 작성한다. 실제 OrderRepository/SampleRepository로
// 검증한다(docs/SPEC.md ADR-002 - 파일 I/O는 mock 없이 실제 객체로 테스트).
#include <cstdio>
#include <string>

#include <gtest/gtest.h>

#include "Controller/MonitoringController.h"
#include "Model/OrderStatus.h"
#include "Repository/OrderRepository.h"
#include "Repository/SampleRepository.h"
#include "TestSupport/FakeConsoleIO.h"
#include "View/MonitoringView.h"

using Controller::MonitoringController;
using Repository::OrderRepository;
using Repository::SampleRepository;
using TestSupport::FakeConsoleIO;
using View::MonitoringView;

namespace {

class MonitoringControllerTest : public ::testing::Test {
protected:
    void SetUp() override {
        std::remove(orderPath_.c_str());
        std::remove(samplePath_.c_str());
    }

    void TearDown() override {
        std::remove(orderPath_.c_str());
        std::remove(samplePath_.c_str());
    }

    Model::Sample makeSample(const std::string& id, const std::string& name, int stockQty) const {
        Model::Sample sample;
        sample.id = id;
        sample.name = name;
        sample.avgProductionTimeMin = 60.0;
        sample.yield = 0.88;
        sample.stockQty = stockQty;
        return sample;
    }

    Model::Order makeOrder(
        const std::string& orderId, const std::string& sampleId, int quantity, const std::string& status) const {
        Model::Order order;
        order.orderId = orderId;
        order.sampleId = sampleId;
        order.customerName = "삼성전자 파운드리";
        order.quantity = quantity;
        order.status = status;
        order.createdAt = "2026-07-14T09:00:00";
        return order;
    }

    std::string orderPath_ = "monitoring_controller_test_orders.json";
    std::string samplePath_ = "monitoring_controller_test_samples.json";
};

}  // namespace

// AC: 데이터가 없으면 예외 없이 0건/데이터 없음으로 표시된다.
TEST_F(MonitoringControllerTest, NoDataShowsZeroCountsAndNoDataMessage) {
    OrderRepository orderRepo(orderPath_);
    SampleRepository sampleRepo(samplePath_);
    FakeConsoleIO io;
    MonitoringView view(io);
    MonitoringController controller(orderRepo, sampleRepo, view);

    controller.process();

    EXPECT_NE(io.allOutput().find("0건"), std::string::npos);
    EXPECT_NE(io.allOutput().find("데이터 없음"), std::string::npos);
}

// AC: 각 상태별 건수가 정확히 집계되고, REJECTED 주문은 집계에서 제외된다.
TEST_F(MonitoringControllerTest, AggregatesOrderCountsExcludingRejected) {
    OrderRepository orderRepo(orderPath_);
    SampleRepository sampleRepo(samplePath_);
    sampleRepo.create(makeSample("SMP-001", "SiC 파워기판-6인치", 30));
    orderRepo.create(makeOrder("ORD-0001", "SMP-001", 3, Model::OrderStatus::RESERVED));
    orderRepo.create(makeOrder("ORD-0002", "SMP-001", 5, Model::OrderStatus::CONFIRMED));
    orderRepo.create(makeOrder("ORD-0003", "SMP-001", 7, Model::OrderStatus::REJECTED));

    FakeConsoleIO io;
    MonitoringView view(io);
    MonitoringController controller(orderRepo, sampleRepo, view);

    controller.process();

    EXPECT_NE(io.allOutput().find("1건"), std::string::npos);  // RESERVED 1건
    // REJECTED는 어떤 카운트에도 기여하지 않는다 - 3건짜리 합계가 없어야 한다.
    EXPECT_EQ(io.allOutput().find("REJECTED"), std::string::npos);
}

// AC: 재고 상태(여유/부족/고갈)가 samples.json + orders.json의 미출고 수요를
// 조합해 정확히 판정되어 표시된다.
TEST_F(MonitoringControllerTest, StockStatusReflectsPendingDemandFromOrders) {
    OrderRepository orderRepo(orderPath_);
    SampleRepository sampleRepo(samplePath_);
    sampleRepo.create(makeSample("SMP-001", "SiC 파워기판-6인치", 30));
    orderRepo.create(makeOrder("ORD-0001", "SMP-001", 28, Model::OrderStatus::RESERVED));

    FakeConsoleIO io;
    MonitoringView view(io);
    MonitoringController controller(orderRepo, sampleRepo, view);

    controller.process();

    EXPECT_NE(io.allOutput().find("SiC 파워기판-6인치"), std::string::npos);
    EXPECT_NE(io.allOutput().find("여유"), std::string::npos);  // 30 - 28 = 2 > 0
}

// AC: 주문 접수/승인/거절 등으로 데이터가 바뀐 뒤 재조회하면 최신 값이 반영된다.
TEST_F(MonitoringControllerTest, ReflectsLatestDataAfterRepositoryChange) {
    OrderRepository orderRepo(orderPath_);
    SampleRepository sampleRepo(samplePath_);
    sampleRepo.create(makeSample("SMP-001", "SiC 파워기판-6인치", 30));
    orderRepo.create(makeOrder("ORD-0001", "SMP-001", 5, Model::OrderStatus::RESERVED));

    FakeConsoleIO firstIo;
    MonitoringView firstView(firstIo);
    MonitoringController firstController(orderRepo, sampleRepo, firstView);
    firstController.process();
    EXPECT_NE(firstIo.allOutput().find("1건"), std::string::npos);

    Model::Order confirmed = orderRepo.findById("ORD-0001").value();
    confirmed.status = Model::OrderStatus::RELEASED;
    orderRepo.update(confirmed);

    FakeConsoleIO secondIo;
    MonitoringView secondView(secondIo);
    MonitoringController secondController(orderRepo, sampleRepo, secondView);
    secondController.process();

    EXPECT_NE(secondIo.allOutput().find("0건"), std::string::npos);  // RESERVED가 이제 0건
    EXPECT_NE(secondIo.allOutput().find("1건"), std::string::npos);  // RELEASED가 이제 1건
}
