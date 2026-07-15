// 반입 출처: Mission1/DataMonitor (tests/StockStatusTests.cpp) — 이 저장소의
// Model::Sample/Model::Order/Aggregator 네임스페이스 규칙에 맞춰 이식.
#include <string>
#include <vector>

#include <gtest/gtest.h>

#include "Aggregator/StockStatus.h"
#include "Model/Order.h"
#include "Model/Sample.h"

// docs/features/monitoring.md Acceptance Criteria 및 여유율 계산식 커버.

namespace {

Model::Sample makeSample(const std::string& id, int stockQty) {
    Model::Sample sample;
    sample.id = id;
    sample.name = id + "-name";
    sample.stockQty = stockQty;
    return sample;
}

Model::Order makeOrder(const std::string& sampleId, const std::string& status, int quantity) {
    Model::Order order;
    order.sampleId = sampleId;
    order.status = status;
    order.quantity = quantity;
    return order;
}

TEST(StockStatusTest, ZeroStockIsAlwaysDepleted) {
    const std::vector<Model::Sample> samples = {makeSample("SMP-001", 0)};
    const std::vector<Model::Order> orders = {};

    const auto statuses = Aggregator::evaluateStockStatus(samples, orders);

    ASSERT_EQ(statuses.size(), 1U);
    EXPECT_EQ(statuses[0].state, Aggregator::StockState::Depleted);
    EXPECT_EQ(Aggregator::toDisplayString(statuses[0].state), "고갈");
    EXPECT_DOUBLE_EQ(statuses[0].surplusRatioPercent, 0.0);
}

TEST(StockStatusTest, StockLessThanPendingDemandIsLow) {
    const std::vector<Model::Sample> samples = {makeSample("SMP-001", 5)};
    const std::vector<Model::Order> orders = {
        makeOrder("SMP-001", "RESERVED", 3),
        makeOrder("SMP-001", "CONFIRMED", 4),
    };  // 합계 수요 7 > 재고 5

    const auto statuses = Aggregator::evaluateStockStatus(samples, orders);

    ASSERT_EQ(statuses.size(), 1U);
    EXPECT_EQ(statuses[0].pendingDemandQty, 7);
    EXPECT_EQ(statuses[0].state, Aggregator::StockState::Low);
    EXPECT_EQ(Aggregator::toDisplayString(statuses[0].state), "부족");
    // 원값 (5 - 7) / 5 * 100 = -40% 이지만 0으로 클램프한다
    EXPECT_NEAR(statuses[0].surplusRatioPercent, 0.0, 0.001);
}

TEST(StockStatusTest, StockCoveringDemandIsSufficient) {
    const std::vector<Model::Sample> samples = {makeSample("SMP-001", 10)};
    const std::vector<Model::Order> orders = {
        makeOrder("SMP-001", "PRODUCING", 4),
    };

    const auto statuses = Aggregator::evaluateStockStatus(samples, orders);

    ASSERT_EQ(statuses.size(), 1U);
    EXPECT_EQ(statuses[0].state, Aggregator::StockState::Sufficient);
    EXPECT_EQ(Aggregator::toDisplayString(statuses[0].state), "여유");
    // 여유율 = (10 - 4) / 10 * 100 = 60%
    EXPECT_NEAR(statuses[0].surplusRatioPercent, 60.0, 0.001);
}

TEST(StockStatusTest, ReleasedAndRejectedOrdersDoNotCountAsPendingDemand) {
    const std::vector<Model::Sample> samples = {makeSample("SMP-001", 5)};
    const std::vector<Model::Order> orders = {
        makeOrder("SMP-001", "RELEASED", 100),
        makeOrder("SMP-001", "REJECTED", 100),
    };

    const auto statuses = Aggregator::evaluateStockStatus(samples, orders);

    ASSERT_EQ(statuses.size(), 1U);
    EXPECT_EQ(statuses[0].pendingDemandQty, 0);
    EXPECT_EQ(statuses[0].state, Aggregator::StockState::Sufficient);
}

TEST(StockStatusTest, ReturnsEmptyListWhenNoSamples) {
    const auto statuses = Aggregator::evaluateStockStatus({}, {});
    EXPECT_TRUE(statuses.empty());
}

}  // namespace
