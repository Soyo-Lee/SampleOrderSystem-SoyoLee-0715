#pragma once

// 1. 표준 라이브러리
#include <functional>
#include <string>

// 2. 프로젝트 헤더
#include "Model/Order.h"
#include "Model/Sample.h"
#include "Repository/OrderRepository.h"
#include "Repository/SampleRepository.h"
#include "View/OrderApprovalView.h"

namespace Controller {

// docs/features/order-approval-rejection.md 승인/거절 오케스트레이션 Controller.
// OrderApprovalDecision(순수 판정)/OrderApprovalView(화면)를 Repository(영속화)와
// 묶어 실제 메뉴 플로우를 완성한다 - 계층 책임: 이 클래스는 조합만 하고, 판정
// 로직 자체는 OrderApprovalDecision.h에 남긴다.
class OrderApprovalController {
public:
    // nowProvider: PRODUCING 전환 시 productionQueuedAt에 기록할 "현재 시각"을
    // 공급한다. 시스템 시계를 직접 호출하지 않고 호출자가 주입한다(docs/SPEC.md
    // ADR-002, docs/features/lazy-production-progress.md) - 실제 앱 진입점에서만
    // std::chrono::system_clock::now() 기반 provider를 넘긴다.
    OrderApprovalController(Repository::OrderRepository& orderRepository, Repository::SampleRepository& sampleRepository,
        View::OrderApprovalView& view, std::function<std::string()> nowProvider);
    ~OrderApprovalController() = default;

    OrderApprovalController(const OrderApprovalController&) = delete;
    OrderApprovalController& operator=(const OrderApprovalController&) = delete;

    // RESERVED 주문 목록 표시 -> 번호 선택 -> 재고 확인 -> 승인/거절 선택 ->
    // 판정 적용 및 영속화 -> 결과 표시까지 한 사이클을 처리한다.
    void process();

private:
    // 재고 충분/부족 여부에 따라 안내 화면을 표시한다(docs/PLAN.md Phase 9 —
    // Long Method 분해).
    void reportStockStatus(const Model::Order& order, const Model::Sample& sample) const;

    // Y/N이 아닌 입력을 반복 재입력받아, 유효한 승인/거절 선택 문자열을
    // 반환할 때까지 재프롬프트한다.
    std::string resolveApprovalDecision() const;

    Repository::OrderRepository& orderRepository_;
    Repository::SampleRepository& sampleRepository_;
    View::OrderApprovalView& view_;
    std::function<std::string()> nowProvider_;
};

}  // namespace Controller
