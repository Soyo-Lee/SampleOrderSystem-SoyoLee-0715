// Phase 7: docs/features/monitoring.md 모니터링 화면 View. TDD Red 단계 —
// 구현 전에 먼저 작성한다. Aggregator(순수 집계/판정)의 결과를 받아 화면에
// 표시하는 책임만 가진다(계층 분리: 집계 로직 자체는 여기서 재구현하지 않는다).
#include <string>
#include <vector>

#include <gtest/gtest.h>

#include "Aggregator/OrderStatusSummary.h"
#include "Aggregator/StockStatus.h"
#include "TestSupport/FakeConsoleIO.h"
#include "View/MonitoringView.h"

using TestSupport::FakeConsoleIO;
using View::MonitoringView;

namespace {

Aggregator::StockStatus makeStockStatus(const std::string& sampleId, const std::string& sampleName, int stockQty,
    int pendingDemandQty, Aggregator::StockState state, double surplusRatioPercent) {
    Aggregator::StockStatus status;
    status.sampleId = sampleId;
    status.sampleName = sampleName;
    status.stockQty = stockQty;
    status.pendingDemandQty = pendingDemandQty;
    status.state = state;
    status.surplusRatioPercent = surplusRatioPercent;
    return status;
}

}  // namespace

// AC: 각 상태별 건수가 정확히 집계되어 표시된다.
TEST(MonitoringViewTest, ShowOrderStatusSummaryDisplaysCountsPerStatus) {
    FakeConsoleIO io;
    MonitoringView view(io);
    Aggregator::OrderStatusSummary summary;
    summary.reservedCount = 3;
    summary.confirmedCount = 8;
    summary.producingCount = 3;
    summary.releasedCount = 18;

    view.showOrderStatusSummary(summary);

    EXPECT_NE(io.allOutput().find("RESERVED"), std::string::npos);
    EXPECT_NE(io.allOutput().find("3건"), std::string::npos);
    EXPECT_NE(io.allOutput().find("CONFIRMED"), std::string::npos);
    EXPECT_NE(io.allOutput().find("8건"), std::string::npos);
    EXPECT_NE(io.allOutput().find("PRODUCING"), std::string::npos);
    EXPECT_NE(io.allOutput().find("RELEASED"), std::string::npos);
    EXPECT_NE(io.allOutput().find("18건"), std::string::npos);
}

// AC: 데이터가 없거나 비어 있어도 예외 없이 0건으로 표시된다.
TEST(MonitoringViewTest, ShowOrderStatusSummaryWithAllZeroDisplaysZeroCounts) {
    FakeConsoleIO io;
    MonitoringView view(io);
    Aggregator::OrderStatusSummary summary;  // 전부 기본값 0

    view.showOrderStatusSummary(summary);

    EXPECT_NE(io.allOutput().find("RESERVED"), std::string::npos);
    EXPECT_NE(io.allOutput().find("0건"), std::string::npos);
}

// AC: 시료별 재고 상태(여유/부족/고갈)와 여유율이 표시된다.
TEST(MonitoringViewTest, ShowStockStatusDisplaysSampleRowsWithStateAndRatio) {
    FakeConsoleIO io;
    MonitoringView view(io);
    const std::vector<Aggregator::StockStatus> statuses = {
        makeStockStatus("SMP-001", "실리콘 웨이퍼-8인치", 480, 96, Aggregator::StockState::Sufficient, 80.0),
        makeStockStatus("SMP-002", "SiC 파워기판-6인치", 30, 28, Aggregator::StockState::Low, 6.0),
        makeStockStatus("SMP-003", "산화막 웨이퍼-SiO2", 0, 0, Aggregator::StockState::Depleted, 0.0),
    };

    view.showStockStatus(statuses);

    EXPECT_NE(io.allOutput().find("실리콘 웨이퍼-8인치"), std::string::npos);
    EXPECT_NE(io.allOutput().find("480"), std::string::npos);
    EXPECT_NE(io.allOutput().find("여유"), std::string::npos);
    EXPECT_NE(io.allOutput().find("80%"), std::string::npos);

    EXPECT_NE(io.allOutput().find("SiC 파워기판-6인치"), std::string::npos);
    EXPECT_NE(io.allOutput().find("부족"), std::string::npos);
    EXPECT_NE(io.allOutput().find("6%"), std::string::npos);

    EXPECT_NE(io.allOutput().find("산화막 웨이퍼-SiO2"), std::string::npos);
    EXPECT_NE(io.allOutput().find("고갈"), std::string::npos);
    EXPECT_NE(io.allOutput().find("0%"), std::string::npos);
}

// AC: 재고 데이터가 없으면 예외 없이 "데이터 없음"으로 표시된다.
TEST(MonitoringViewTest, ShowStockStatusWithEmptyListDisplaysNoDataMessage) {
    FakeConsoleIO io;
    MonitoringView view(io);

    view.showStockStatus({});

    EXPECT_NE(io.allOutput().find("데이터 없음"), std::string::npos);
}
