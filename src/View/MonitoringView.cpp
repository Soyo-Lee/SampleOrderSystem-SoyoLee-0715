// 1. 대응 헤더
#include "MonitoringView.h"

// 2. 표준 라이브러리
#include <cmath>
#include <sstream>

namespace View {

namespace {

// 여유율(%)을 화면 표시용 정수로 반올림한다.
int roundToPercent(double surplusRatioPercent) {
    return static_cast<int>(std::lround(surplusRatioPercent));
}

}  // namespace

MonitoringView::MonitoringView(IConsoleIO& io) : io_(io) {
}

void MonitoringView::showOrderStatusSummary(const Aggregator::OrderStatusSummary& summary) {
    std::ostringstream out;
    out << "상태별 주문 현황\n"
        << "RESERVED    " << summary.reservedCount << "건\n"
        << "CONFIRMED   " << summary.confirmedCount << "건\n"
        << "PRODUCING   " << summary.producingCount << "건\n"
        << "RELEASED    " << summary.releasedCount << "건\n";
    io_.write(out.str());
}

void MonitoringView::showStockStatus(const std::vector<Aggregator::StockStatus>& statuses) {
    if (statuses.empty()) {
        io_.write("재고 현황\n데이터 없음\n");
        return;
    }

    std::ostringstream out;
    out << "재고 현황\n"
        << "시료명              재고     상태    잔여율\n";
    for (const auto& status : statuses) {
        out << status.sampleName << "   " << status.stockQty << " ea   " << Aggregator::toDisplayString(status.state)
            << "    " << roundToPercent(status.surplusRatioPercent) << "%\n";
    }
    io_.write(out.str());
}

}  // namespace View
