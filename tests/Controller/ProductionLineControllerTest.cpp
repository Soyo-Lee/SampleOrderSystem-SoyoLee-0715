// Phase 5: 생산 라인 컨트롤러 - Repository에서 읽어 Lazy 재계산 후 완료 전환분을
// 저장소에 반영하고 View로 표시한다. Repository는 OrderRepository/SampleRepository
// (인터페이스가 없어 GoogleMock 주입이 불가능 - 시그니처 변경 금지) 실 구현체를 임시
// 파일로 사용하고(기존 OrderRepositoryTest/SampleRepositoryTest와 동일 관례), 콘솔
// 출력은 FakeConsoleIO(TestSupport, 손으로 만든 테스트 대역)로 검증한다. "현재 시각"은
// 이 컨트롤러 계층에서만 실제 시스템 시계를 호출하므로(docs/features/
// lazy-production-progress.md), 테스트는 시계를 흉내내는 대신 "이미 확실히 지난
// 과거 시각"과 "확실히 끝나지 않을 만큼 긴 소요시간"으로 결정론적 케이스를 구성한다.
#include <chrono>
#include <cstdio>
#include <string>

#include <gtest/gtest.h>

#include "Controller/ProductionLineController.h"
#include "Domain/TimeUtil.h"
#include "Model/Order.h"
#include "Model/OrderStatus.h"
#include "Model/Sample.h"
#include "Repository/OrderRepository.h"
#include "Repository/SampleRepository.h"
#include "TestSupport/FakeConsoleIO.h"
#include "View/ProductionLineView.h"

using Controller::ProductionLineController;
using Repository::OrderRepository;
using Repository::SampleRepository;
using TestSupport::FakeConsoleIO;
using View::ProductionLineView;

namespace {

class ProductionLineControllerTest : public ::testing::Test {
protected:
    void TearDown() override {
        std::remove(orderPath_.c_str());
        std::remove(samplePath_.c_str());
    }

    std::string orderPath_ = "production_line_controller_test_orders.json";
    std::string samplePath_ = "production_line_controller_test_samples.json";
};

}  // namespace

TEST_F(ProductionLineControllerTest, RunTransitionsLongPastOrderToConfirmedAndUpdatesStock) {
    {
        SampleRepository sampleRepo(samplePath_);
        Model::Sample sample;
        sample.id = "SMP-1";
        sample.name = "테스트 시료";
        sample.avgProductionTimeMin = 1.0;
        sample.yield = 1.0;
        sample.stockQty = 5;
        sampleRepo.create(sample);

        OrderRepository orderRepo(orderPath_);
        Model::Order order;
        order.orderId = "ORD-OLD";
        order.sampleId = "SMP-1";
        order.customerName = "고객";
        order.quantity = 3;
        order.status = Model::OrderStatus::PRODUCING;
        order.createdAt = "2000-01-01T00:00:00";
        order.actualProductionQty = 3;
        order.productionQueuedAt = "2000-01-01T00:00:00";  // 확실히 지난 과거 - 소요시간 3분이면 이미 완료
        orderRepo.create(order);
    }

    OrderRepository orderRepo(orderPath_);
    SampleRepository sampleRepo(samplePath_);
    FakeConsoleIO io;
    ProductionLineView view(io);
    ProductionLineController controller(orderRepo, sampleRepo, view);

    controller.run();

    const auto updatedOrder = orderRepo.findById("ORD-OLD");
    ASSERT_TRUE(updatedOrder.has_value());
    EXPECT_EQ(updatedOrder->status, Model::OrderStatus::CONFIRMED);

    const auto updatedSample = sampleRepo.findById("SMP-1");
    ASSERT_TRUE(updatedSample.has_value());
    EXPECT_EQ(updatedSample->stockQty, 8);  // 5(기존) + 3(생산)

    EXPECT_NE(io.allOutput().find("생산 대기 없음"), std::string::npos);
}

TEST_F(ProductionLineControllerTest, RunDisplaysStillProducingOrderWithoutTransitioningIt) {
    {
        SampleRepository sampleRepo(samplePath_);
        Model::Sample sample;
        sample.id = "SMP-2";
        sample.name = "장시간 시료";
        sample.avgProductionTimeMin = 100000.0;  // 매우 긴 소요시간 -> 테스트 중 절대 완료 안 됨
        sample.yield = 1.0;
        sample.stockQty = 0;
        sampleRepo.create(sample);

        OrderRepository orderRepo(orderPath_);
        Model::Order order;
        order.orderId = "ORD-NEW";
        order.sampleId = "SMP-2";
        order.customerName = "고객";
        order.quantity = 1;
        order.status = Model::OrderStatus::PRODUCING;
        const std::string nowIso = Domain::toIso8601(std::chrono::system_clock::now());
        order.createdAt = nowIso;
        order.actualProductionQty = 1;
        order.productionQueuedAt = nowIso;
        orderRepo.create(order);
    }

    OrderRepository orderRepo(orderPath_);
    SampleRepository sampleRepo(samplePath_);
    FakeConsoleIO io;
    ProductionLineView view(io);
    ProductionLineController controller(orderRepo, sampleRepo, view);

    controller.run();

    const auto stillOrder = orderRepo.findById("ORD-NEW");
    ASSERT_TRUE(stillOrder.has_value());
    EXPECT_EQ(stillOrder->status, Model::OrderStatus::PRODUCING);  // 저장소에 CONFIRMED로 잘못 저장되지 않음

    EXPECT_NE(io.allOutput().find("ORD-NEW"), std::string::npos);
    EXPECT_NE(io.allOutput().find("장시간 시료"), std::string::npos);
}

TEST_F(ProductionLineControllerTest, RunShowsEmptyQueueWhenNoProducingOrdersExist) {
    OrderRepository orderRepo(orderPath_);
    SampleRepository sampleRepo(samplePath_);
    FakeConsoleIO io;
    ProductionLineView view(io);
    ProductionLineController controller(orderRepo, sampleRepo, view);

    controller.run();

    EXPECT_NE(io.allOutput().find("생산 대기 없음"), std::string::npos);
}
