// Phase 1: 공유 순수 함수(실 생산량/총 생산 시간 계산). Phase 4/5가 이 함수를 재사용한다
// (docs/PLAN.md Phase 1, docs/features/order-approval-rejection.md).
#include <stdexcept>

#include <gtest/gtest.h>

#include "Domain/ProductionCalculator.h"

TEST(ProductionCalculatorTest, CalculatesCeilingOfShortageDividedByYield) {
    // 부족분 170, yield 0.88 -> 170/0.88 = 193.18... -> ceil = 194
    const Domain::ProductionPlan plan = Domain::calculateProductionPlan(
        /*quantity=*/200, /*stockQty=*/30, /*yield=*/0.88, /*avgProductionTimeMin=*/60.0);

    EXPECT_EQ(plan.actualProductionQty, 194);
}

TEST(ProductionCalculatorTest, ReturnsZeroWhenStockCoversQuantity) {
    const Domain::ProductionPlan plan = Domain::calculateProductionPlan(
        /*quantity=*/5, /*stockQty=*/10, /*yield=*/0.9, /*avgProductionTimeMin=*/30.0);

    EXPECT_EQ(plan.actualProductionQty, 0);
    EXPECT_DOUBLE_EQ(plan.totalProductionTimeMin, 0.0);
}

TEST(ProductionCalculatorTest, ReturnsZeroWhenStockExactlyMatchesQuantity) {
    const Domain::ProductionPlan plan = Domain::calculateProductionPlan(
        /*quantity=*/10, /*stockQty=*/10, /*yield=*/0.9, /*avgProductionTimeMin=*/30.0);

    EXPECT_EQ(plan.actualProductionQty, 0);
}

TEST(ProductionCalculatorTest, MultipliesAvgTimeByActualQtyForTotalTime) {
    // 부족분 170, yield 1.0 -> 실 생산량 170, 총 생산시간 = 60 * 170 = 10200
    const Domain::ProductionPlan plan = Domain::calculateProductionPlan(
        /*quantity=*/200, /*stockQty=*/30, /*yield=*/1.0, /*avgProductionTimeMin=*/60.0);

    EXPECT_EQ(plan.actualProductionQty, 170);
    EXPECT_DOUBLE_EQ(plan.totalProductionTimeMin, 60.0 * 170);
}

TEST(ProductionCalculatorTest, ThrowsWhenYieldIsZeroOrNegative) {
    EXPECT_THROW(Domain::calculateProductionPlan(100, 10, 0.0, 10.0), std::invalid_argument);
    EXPECT_THROW(Domain::calculateProductionPlan(100, 10, -0.5, 10.0), std::invalid_argument);
}
