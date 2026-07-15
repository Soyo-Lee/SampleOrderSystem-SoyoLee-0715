// Phase 1: docs/SPEC.md 2.4절 - 생산 큐는 별도 파일 없이 PRODUCING 상태 Order의
// 파생 뷰로 구현한다(productionQueuedAt 오름차순 = FIFO).
#include <string>
#include <vector>

#include <gtest/gtest.h>

#include "Aggregator/ProductionQueue.h"
#include "Model/Order.h"

namespace {

Model::Order makeOrder(const std::string& orderId, const std::string& status,
                        const std::string& queuedAt) {
    Model::Order order;
    order.orderId = orderId;
    order.status = status;
    if (!queuedAt.empty()) {
        order.productionQueuedAt = queuedAt;
    }
    return order;
}

}  // namespace

TEST(ProductionQueueTest, FiltersOnlyProducingOrders) {
    const std::vector<Model::Order> orders = {
        makeOrder("ORD-1", "RESERVED", ""),
        makeOrder("ORD-2", "PRODUCING", "2026-07-14T10:00:00"),
        makeOrder("ORD-3", "CONFIRMED", ""),
        makeOrder("ORD-4", "REJECTED", ""),
        makeOrder("ORD-5", "RELEASED", ""),
    };

    const std::vector<Model::Order> queue = Aggregator::deriveProductionQueue(orders);

    ASSERT_EQ(queue.size(), 1u);
    EXPECT_EQ(queue[0].orderId, "ORD-2");
}

TEST(ProductionQueueTest, SortsByProductionQueuedAtAscendingFifoOrder) {
    const std::vector<Model::Order> orders = {
        makeOrder("ORD-LATE", "PRODUCING", "2026-07-14T17:45:00"),
        makeOrder("ORD-EARLY", "PRODUCING", "2026-07-14T17:20:00"),
        makeOrder("ORD-MID", "PRODUCING", "2026-07-14T17:30:00"),
    };

    const std::vector<Model::Order> queue = Aggregator::deriveProductionQueue(orders);

    ASSERT_EQ(queue.size(), 3u);
    EXPECT_EQ(queue[0].orderId, "ORD-EARLY");
    EXPECT_EQ(queue[1].orderId, "ORD-MID");
    EXPECT_EQ(queue[2].orderId, "ORD-LATE");
}

TEST(ProductionQueueTest, ReturnsEmptyWhenNoProducingOrders) {
    const std::vector<Model::Order> orders = {
        makeOrder("ORD-1", "RESERVED", ""),
        makeOrder("ORD-2", "CONFIRMED", ""),
    };

    EXPECT_TRUE(Aggregator::deriveProductionQueue(orders).empty());
}

TEST(ProductionQueueTest, ReturnsEmptyWhenOrdersEmpty) {
    EXPECT_TRUE(Aggregator::deriveProductionQueue({}).empty());
}
