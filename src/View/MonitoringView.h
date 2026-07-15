#pragma once

// 1. 표준 라이브러리
#include <vector>

// 2. 프로젝트 헤더
#include "Aggregator/OrderStatusSummary.h"
#include "Aggregator/StockStatus.h"
#include "IConsoleIO.h"

namespace View {

// docs/features/monitoring.md 모니터링 화면 전용 View. Aggregator(순수 집계/
// 판정) 결과를 화면에 표시하는 책임만 가진다(계층 분리: 집계 로직 자체는
// Aggregator에 있다 - 여기서는 재구현하지 않는다).
class MonitoringView {
public:
    explicit MonitoringView(IConsoleIO& io);
    ~MonitoringView() = default;

    MonitoringView(const MonitoringView&) = delete;
    MonitoringView& operator=(const MonitoringView&) = delete;

    // 상태별 주문 현황(RESERVED/CONFIRMED/PRODUCING/RELEASED 건수)을 표시한다.
    // 값이 전부 0이어도(데이터 없음) 예외 없이 "0건"으로 표시한다.
    void showOrderStatusSummary(const Aggregator::OrderStatusSummary& summary);

    // 시료별 재고 현황(재고/상태/여유율)을 표시한다. statuses가 비어 있으면
    // "데이터 없음"을 표시한다(등록된 시료가 없는 경우).
    void showStockStatus(const std::vector<Aggregator::StockStatus>& statuses);

private:
    IConsoleIO& io_;
};

}  // namespace View
