// docs/features/lazy-production-progress.md 3절 재계산 알고리즘. 순수 함수 -
// 고정된 "현재 시각" 값을 주입해 (a) 완료 전환+재고 반영, (b) 진행 중인 주문의
// 진행률/예상 완료 시각, (c) 여러 건이 한 번에 완료되는 케이스(FIFO 순차 누적),
// (d) 빈 큐를 각각 검증한다.
#include <chrono>
#include <string>
#include <vector>

#include <gtest/gtest.h>

#include "Domain/ProductionProgressRecalculator.h"
#include "Domain/TimeUtil.h"
#include "Model/Order.h"
#include "Model/OrderStatus.h"
#include "Model/Sample.h"

using namespace std::chrono;

namespace {

system_clock::time_point makeUtcTimePoint(int year, unsigned month, unsigned day, int hour, int minute, int second) {
    return sys_days{std::chrono::year{year} / month / day} + std::chrono::hours{hour} +
           std::chrono::minutes{minute} + std::chrono::seconds{second};
}

Model::Sample makeSample(const std::string& id, double avgProductionTimeMin, double yield, int stockQty) {
    Model::Sample sample;
    sample.id = id;
    sample.name = id + "-name";
    sample.avgProductionTimeMin = avgProductionTimeMin;
    sample.yield = yield;
    sample.stockQty = stockQty;
    return sample;
}

Model::Order makeProducingOrder(const std::string& orderId, const std::string& sampleId, int actualProductionQty,
                                 const std::string& queuedAtIso) {
    Model::Order order;
    order.orderId = orderId;
    order.sampleId = sampleId;
    order.customerName = "고객";
    order.quantity = actualProductionQty;
    order.status = Model::OrderStatus::PRODUCING;
    order.createdAt = queuedAtIso;
    order.actualProductionQty = actualProductionQty;
    order.productionQueuedAt = queuedAtIso;
    return order;
}

}  // namespace

TEST(ProductionProgressRecalculatorTest, ReturnsEmptyResultWhenQueueIsEmpty) {
    const std::vector<Model::Sample> samples = {makeSample("SMP-1", 10.0, 0.9, 5)};
    const auto now = makeUtcTimePoint(2026, 7, 15, 9, 0, 0);

    const Domain::RecalculationResult result = Domain::recalculateProductionProgress({}, samples, now);

    EXPECT_TRUE(result.updatedOrders.empty());
    EXPECT_TRUE(result.stillProducing.empty());
    ASSERT_EQ(result.updatedSamples.size(), 1u);
    EXPECT_EQ(result.updatedSamples[0].stockQty, 5);
}

TEST(ProductionProgressRecalculatorTest, TransitionsToConfirmedAndAddsStockWhenCompletionTimeHasPassed) {
    // 소요시간 = avgProductionTimeMin(10) * actualProductionQty(5) = 50분.
    // 큐 등록 09:00 + 50분 = 09:50 완료. 현재 시각 10:00 -> 이미 완료.
    const std::vector<Model::Sample> samples = {makeSample("SMP-1", 10.0, 0.9, 5)};
    const std::vector<Model::Order> producing = {
        makeProducingOrder("ORD-1", "SMP-1", 5, "2026-07-15T09:00:00"),
    };
    const auto now = makeUtcTimePoint(2026, 7, 15, 10, 0, 0);

    const Domain::RecalculationResult result = Domain::recalculateProductionProgress(producing, samples, now);

    ASSERT_EQ(result.updatedOrders.size(), 1u);
    EXPECT_EQ(result.updatedOrders[0].status, Model::OrderStatus::CONFIRMED);
    ASSERT_EQ(result.updatedSamples.size(), 1u);
    EXPECT_EQ(result.updatedSamples[0].stockQty, 10);  // 5(기존) + 5(생산)
    EXPECT_TRUE(result.stillProducing.empty());
}

TEST(ProductionProgressRecalculatorTest, StillProducingOrderReportsProgressAndExpectedCompletion) {
    // 소요시간 = 10 * 10 = 100분. 큐 등록 09:00, 현재 09:42 -> 경과 42분 -> 42%.
    const std::vector<Model::Sample> samples = {makeSample("SMP-1", 10.0, 0.9, 0)};
    const std::vector<Model::Order> producing = {
        makeProducingOrder("ORD-1", "SMP-1", 10, "2026-07-15T09:00:00"),
    };
    const auto now = makeUtcTimePoint(2026, 7, 15, 9, 42, 0);

    const Domain::RecalculationResult result = Domain::recalculateProductionProgress(producing, samples, now);

    ASSERT_EQ(result.updatedOrders.size(), 1u);
    EXPECT_EQ(result.updatedOrders[0].status, Model::OrderStatus::PRODUCING);
    ASSERT_EQ(result.updatedSamples.size(), 1u);
    EXPECT_EQ(result.updatedSamples[0].stockQty, 0);  // 아직 완료 안 됨 - 재고 미반영

    ASSERT_EQ(result.stillProducing.size(), 1u);
    EXPECT_EQ(result.stillProducing[0].orderId, "ORD-1");
    EXPECT_EQ(result.stillProducing[0].progressPercent, 42);
    const auto expectedCompletion = makeUtcTimePoint(2026, 7, 15, 10, 40, 0);  // 09:00 + 100분
    EXPECT_EQ(result.stillProducing[0].expectedCompletionAt, expectedCompletion);
}

TEST(ProductionProgressRecalculatorTest, ProgressPercentIsClampedToZeroAndHundred) {
    const std::vector<Model::Sample> samples = {makeSample("SMP-1", 10.0, 0.9, 0)};
    const std::vector<Model::Order> producing = {
        makeProducingOrder("ORD-1", "SMP-1", 10, "2026-07-15T09:00:00"),
    };
    // 현재 시각이 큐 등록 시각보다 이전(비정상 상황 방어) -> 진행률 0으로 클램프.
    const auto now = makeUtcTimePoint(2026, 7, 15, 8, 0, 0);

    const Domain::RecalculationResult result = Domain::recalculateProductionProgress(producing, samples, now);

    ASSERT_EQ(result.stillProducing.size(), 1u);
    EXPECT_EQ(result.stillProducing[0].progressPercent, 0);
}

TEST(ProductionProgressRecalculatorTest, MultipleOrdersCompleteAtOnceAfterLongDowntimeInFifoOrder) {
    // ORD-1: 소요 30분, 큐 등록 07:00 -> 계산상 완료 07:30.
    // ORD-2: 소요 60분, 큐 등록 07:10(ORD-1보다 늦게 등록됐지만 단일 라인이므로
    //        ORD-1이 끝나는 07:30부터 시작) -> 계산상 완료 08:30.
    // 현재 시각 09:00(오래 꺼둔 뒤 재실행) -> 둘 다 완료 처리.
    const std::vector<Model::Sample> samples = {
        makeSample("SMP-1", 30.0, 1.0, 0),
        makeSample("SMP-2", 60.0, 1.0, 0),
    };
    const std::vector<Model::Order> producing = {
        makeProducingOrder("ORD-1", "SMP-1", 1, "2026-07-15T07:00:00"),
        makeProducingOrder("ORD-2", "SMP-2", 1, "2026-07-15T07:10:00"),
    };
    const auto now = makeUtcTimePoint(2026, 7, 15, 9, 0, 0);

    const Domain::RecalculationResult result = Domain::recalculateProductionProgress(producing, samples, now);

    ASSERT_EQ(result.updatedOrders.size(), 2u);
    EXPECT_EQ(result.updatedOrders[0].orderId, "ORD-1");
    EXPECT_EQ(result.updatedOrders[0].status, Model::OrderStatus::CONFIRMED);
    EXPECT_EQ(result.updatedOrders[1].orderId, "ORD-2");
    EXPECT_EQ(result.updatedOrders[1].status, Model::OrderStatus::CONFIRMED);

    ASSERT_EQ(result.updatedSamples.size(), 2u);
    EXPECT_EQ(result.updatedSamples[0].stockQty, 1);
    EXPECT_EQ(result.updatedSamples[1].stockQty, 1);
    EXPECT_TRUE(result.stillProducing.empty());
}

TEST(ProductionProgressRecalculatorTest, SecondOrderDoesNotStartBeforeFirstOrderCalculatedCompletion) {
    // ORD-1: 소요 60분, 등록 07:00 -> 완료 08:00.
    // ORD-2: 소요 60분, 등록 07:05(ORD-1 완료 전에 등록됐지만 단일 라인이므로
    //        ORD-1이 끝나는 08:00부터 시작) -> 완료 09:00.
    // 현재 시각 08:30 -> ORD-1은 완료, ORD-2는 아직 진행 중(시작 08:00 기준
    // 경과 30분/60분 = 50%). 만약 ORD-2가 자신의 등록 시각(07:05)부터 시작한
    // 것으로 잘못 계산되면 경과 85분으로 이미 완료 처리(버그)될 것이다.
    const std::vector<Model::Sample> samples = {
        makeSample("SMP-1", 60.0, 1.0, 0),
        makeSample("SMP-2", 60.0, 1.0, 0),
    };
    const std::vector<Model::Order> producing = {
        makeProducingOrder("ORD-1", "SMP-1", 1, "2026-07-15T07:00:00"),
        makeProducingOrder("ORD-2", "SMP-2", 1, "2026-07-15T07:05:00"),
    };
    const auto now = makeUtcTimePoint(2026, 7, 15, 8, 30, 0);

    const Domain::RecalculationResult result = Domain::recalculateProductionProgress(producing, samples, now);

    ASSERT_EQ(result.updatedOrders.size(), 2u);
    EXPECT_EQ(result.updatedOrders[0].status, Model::OrderStatus::CONFIRMED);
    EXPECT_EQ(result.updatedOrders[1].status, Model::OrderStatus::PRODUCING);

    ASSERT_EQ(result.stillProducing.size(), 1u);
    EXPECT_EQ(result.stillProducing[0].orderId, "ORD-2");
    EXPECT_EQ(result.stillProducing[0].progressPercent, 50);
    const auto expectedCompletion = makeUtcTimePoint(2026, 7, 15, 9, 0, 0);
    EXPECT_EQ(result.stillProducing[0].expectedCompletionAt, expectedCompletion);
}

TEST(ProductionProgressRecalculatorTest, DefensivelySkipsOrderMissingActualProductionQty) {
    // 승인 로직 버그로 actualProductionQty가 없는 방어적 상황 - 예외 없이 그대로
    // 통과시키고, 뒤따르는 정상 주문의 FIFO 계산에 영향을 주지 않는다.
    const std::vector<Model::Sample> samples = {makeSample("SMP-1", 10.0, 0.9, 0)};
    std::vector<Model::Order> producing = {
        makeProducingOrder("ORD-BROKEN", "SMP-1", 5, "2026-07-15T09:00:00"),
    };
    producing[0].actualProductionQty.reset();
    const auto now = makeUtcTimePoint(2026, 7, 15, 10, 0, 0);

    const Domain::RecalculationResult result = Domain::recalculateProductionProgress(producing, samples, now);

    ASSERT_EQ(result.updatedOrders.size(), 1u);
    EXPECT_EQ(result.updatedOrders[0].status, Model::OrderStatus::PRODUCING);  // 그대로 유지
    EXPECT_TRUE(result.stillProducing.empty());  // 진행 정보도 만들지 않음(데이터 부족)
    EXPECT_EQ(result.updatedSamples[0].stockQty, 0);  // 재고도 건드리지 않음
}
