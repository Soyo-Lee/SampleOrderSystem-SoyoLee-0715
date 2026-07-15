#pragma once

// 1. 표준 라이브러리
#include <functional>
#include <string>

// 2. 프로젝트 헤더
#include "Repository/OrderRepository.h"
#include "Repository/SampleRepository.h"
#include "View/ShipmentReleaseView.h"

namespace Controller {

// docs/features/shipment-release.md 출고 처리 오케스트레이션 Controller.
// ShipmentReleaseDecision(순수 판정)/ShipmentReleaseView(화면)를 Repository
// (영속화)와 묶어 실제 메뉴 플로우를 완성한다 - 계층 책임: 이 클래스는 조합만
// 하고, 판정 로직 자체는 ShipmentReleaseDecision.h에 남긴다.
class ShipmentReleaseController {
public:
    // nowProvider: 출고 처리 시각("현재 시각")을 공급한다. Order.releasedAt에
    // 영속화되어 재실행 후에도 값이 남고(docs/SPEC.md 2.2절), 결과 화면에도
    // 동일 값을 표시한다. 시스템 시계를 직접 호출하지 않고 호출자가 주입한다
    // (docs/SPEC.md ADR-002) - 실제 앱 진입점에서만 std::chrono::system_clock::
    // now() 기반 provider를 넘긴다.
    ShipmentReleaseController(Repository::OrderRepository& orderRepository, Repository::SampleRepository& sampleRepository,
        View::ShipmentReleaseView& view, std::function<std::string()> nowProvider);
    ~ShipmentReleaseController() = default;

    ShipmentReleaseController(const ShipmentReleaseController&) = delete;
    ShipmentReleaseController& operator=(const ShipmentReleaseController&) = delete;

    // CONFIRMED 주문 목록 표시 -> 번호 선택 -> 출고 판정 적용 및 영속화 ->
    // 결과 표시까지 한 사이클을 처리한다.
    void process();

private:
    Repository::OrderRepository& orderRepository_;
    Repository::SampleRepository& sampleRepository_;
    View::ShipmentReleaseView& view_;
    std::function<std::string()> nowProvider_;
};

}  // namespace Controller
