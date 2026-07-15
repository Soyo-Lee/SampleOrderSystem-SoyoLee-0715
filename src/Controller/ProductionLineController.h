#pragma once

// 2. 프로젝트 헤더
#include "Repository/OrderRepository.h"
#include "Repository/SampleRepository.h"
#include "View/ProductionLineView.h"

namespace Controller {

// Phase 5: 생산 라인 메뉴 컨트롤러. OrderRepository/SampleRepository에서 데이터를
// 읽어 Aggregator::deriveProductionQueue()로 PRODUCING 큐를 뽑고,
// Domain::recalculateProductionProgress()로 Lazy 재계산을 실행한 뒤, 완료 전환분을
// 저장소에 반영하고 View로 표시한다. 실제 시스템 시계(std::chrono::system_clock::now())
// 호출은 이 컨트롤러 계층에서만 이루어진다(docs/features/lazy-production-progress.md
// 3-6절 - 순수 재계산 함수는 시계를 직접 호출하지 않는다).
//
// 메인 메뉴 루프 연결(main.cpp/MainMenuController)은 이 클래스의 책임이 아니다
// (docs/PLAN.md Phase 8).
class ProductionLineController {
public:
    ProductionLineController(Repository::OrderRepository& orderRepository, Repository::SampleRepository& sampleRepository,
                              View::ProductionLineView& view);
    ~ProductionLineController() = default;

    ProductionLineController(const ProductionLineController&) = delete;
    ProductionLineController& operator=(const ProductionLineController&) = delete;

    // 재계산을 트리거하고 결과를 저장소에 반영한 뒤 화면에 표시한다.
    void run();

private:
    Repository::OrderRepository& orderRepository_;
    Repository::SampleRepository& sampleRepository_;
    View::ProductionLineView& view_;
};

}  // namespace Controller
