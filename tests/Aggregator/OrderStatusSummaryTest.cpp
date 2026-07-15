// 반입 출처: Mission1/DataMonitor (tests/OrderStatusSummaryTests.cpp) — 이 저장소의
// Model::Order/Aggregator 네임스페이스 규칙에 맞춰 이식.
#include <string>
#include <vector>

#include <gtest/gtest.h>

#include "Aggregator/OrderStatusSummary.h"
#include "Model/Order.h"

// docs/features/monitoring.md Acceptance Criteria 커버.

namespace {

Model::Order makeOrder(const std::string& status) {
    Model::Order order;
    order.status = status;
    return order;
}

TEST(OrderStatusSummaryTest, CountsEachStatusSeparately) {
    const std::vector<Model::Order> orders = {
        makeOrder("RESERVED"),
        makeOrder("RESERVED"),
        makeOrder("RESERVED"),
        makeOrder("CONFIRMED"),
        makeOrder("PRODUCING"),
        makeOrder("RELEASED"),
    };

    const Aggregator::OrderStatusSummary summary = Aggregator::summarizeOrderStatus(orders);

    EXPECT_EQ(summary.reservedCount, 3);
    EXPECT_EQ(summary.confirmedCount, 1);
    EXPECT_EQ(summary.producingCount, 1);
    EXPECT_EQ(summary.releasedCount, 1);
}

TEST(OrderStatusSummaryTest, ExcludesRejectedFromCounts) {
    const std::vector<Model::Order> orders = {
        makeOrder("REJECTED"),
        makeOrder("REJECTED"),
        makeOrder("CONFIRMED"),
    };

    const Aggregator::OrderStatusSummary summary = Aggregator::summarizeOrderStatus(orders);

    EXPECT_EQ(summary.confirmedCount, 1);
    EXPECT_EQ(summary.reservedCount, 0);
    EXPECT_EQ(summary.producingCount, 0);
    EXPECT_EQ(summary.releasedCount, 0);
}

TEST(OrderStatusSummaryTest, IgnoresUnknownStatusWithoutThrowing) {
    const std::vector<Model::Order> orders = {
        makeOrder("UNKNOWN_STATUS"),
        makeOrder("RELEASED"),
    };

    Aggregator::OrderStatusSummary summary;
    EXPECT_NO_THROW(summary = Aggregator::summarizeOrderStatus(orders));
    EXPECT_EQ(summary.releasedCount, 1);
}

TEST(OrderStatusSummaryTest, ReturnsAllZerosWhenOrdersEmpty) {
    const Aggregator::OrderStatusSummary summary = Aggregator::summarizeOrderStatus({});

    EXPECT_EQ(summary.reservedCount, 0);
    EXPECT_EQ(summary.confirmedCount, 0);
    EXPECT_EQ(summary.producingCount, 0);
    EXPECT_EQ(summary.releasedCount, 0);
}

}  // namespace
