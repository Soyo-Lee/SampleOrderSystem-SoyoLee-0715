#pragma once

// 2. 프로젝트 헤더
#include "Repository/OrderRepository.h"
#include "Repository/SampleRepository.h"
#include "View/MonitoringView.h"

namespace Controller {

// docs/features/monitoring.md 모니터링 오케스트레이션 Controller.
// Aggregator(순수 집계/판정)와 MonitoringView(화면)를 Repository(영속화)와
// 묶어 실제 모니터링 메뉴 플로우를 완성한다 - 계층 책임: 이 클래스는 조합만
// 하고, 집계/판정 로직 자체는 Aggregator에 남긴다(Phase 0에서 이식된
// OrderStatusSummary/StockStatus를 재사용).
class MonitoringController {
public:
    MonitoringController(
        Repository::OrderRepository& orderRepository, Repository::SampleRepository& sampleRepository, View::MonitoringView& view);
    ~MonitoringController() = default;

    MonitoringController(const MonitoringController&) = delete;
    MonitoringController& operator=(const MonitoringController&) = delete;

    // 주문/재고 저장소를 다시 읽어 상태별 주문 현황과 시료별 재고 현황을
    // 표시한다. 호출할 때마다 저장소를 새로 조회하므로, 다른 메뉴가 데이터를
    // 바꾼 뒤 재호출하면 최신 값이 반영된다.
    void process();

private:
    Repository::OrderRepository& orderRepository_;
    Repository::SampleRepository& sampleRepository_;
    View::MonitoringView& view_;
};

}  // namespace Controller
