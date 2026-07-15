// docs/PLAN.md Phase 9: filterByStatus 통합. TDD Red 단계 — 구현 전에 먼저
// 작성한다(doc_temp/refactoring_check.md 2.1절(B) 근거).
#include <gtest/gtest.h>

#include "Model/OrderFilter.h"
#include "Model/OrderStatus.h"

namespace {

Model::Order makeOrder(const std::string& orderId, const std::string& status) {
    Model::Order order;
    order.orderId = orderId;
    order.status = status;
    return order;
}

}  // namespace

TEST(OrderFilterTest, FilterByStatusReturnsOnlyMatchingOrders) {
    const std::vector<Model::Order> orders = {
        makeOrder("ORD-1", Model::OrderStatus::RESERVED),
        makeOrder("ORD-2", Model::OrderStatus::CONFIRMED),
        makeOrder("ORD-3", Model::OrderStatus::RESERVED),
    };

    const auto result = Model::filterByStatus(orders, Model::OrderStatus::RESERVED);

    ASSERT_EQ(result.size(), 2u);
    EXPECT_EQ(result[0].orderId, "ORD-1");
    EXPECT_EQ(result[1].orderId, "ORD-3");
}

TEST(OrderFilterTest, FilterByStatusReturnsEmptyWhenNoneMatch) {
    const std::vector<Model::Order> orders = {
        makeOrder("ORD-1", Model::OrderStatus::CONFIRMED),
    };

    EXPECT_TRUE(Model::filterByStatus(orders, Model::OrderStatus::RESERVED).empty());
}

TEST(OrderFilterTest, FilterByStatusReturnsEmptyForEmptyInput) {
    EXPECT_TRUE(Model::filterByStatus({}, Model::OrderStatus::RESERVED).empty());
}
