#pragma once

// 1. 표준 라이브러리
#include <chrono>
#include <string>
#include <vector>

// 2. 프로젝트 헤더
#include "Model/Order.h"
#include "Model/Sample.h"

namespace Domain {

// 화면 표시용 진행 정보. 아직 PRODUCING 상태로 남아 있는 주문에 대해서만 만들어진다.
struct ProgressInfo {
    std::string orderId;
    int progressPercent = 0;
    std::chrono::system_clock::time_point expectedCompletionAt;
};

struct RecalculationResult {
    // 입력 producingOrders와 같은 개수 - 완료 판정된 항목은 status가 CONFIRMED로
    // 바뀌어 담긴다(방어적으로 건너뛴 항목은 입력 그대로 담긴다).
    std::vector<Model::Order> updatedOrders;

    // 입력 samples와 같은 개수 - 완료 판정된 주문의 실 생산량만큼 stockQty가
    // 반영된 전체 시료 목록.
    std::vector<Model::Sample> updatedSamples;

    // 아직 완료되지 않은(PRODUCING 유지) 주문의 진행률/예상 완료 시각. FIFO 순서를
    // 유지한다(첫 항목 = 현재 처리 중, 나머지 = 대기 중).
    std::vector<ProgressInfo> stillProducing;
};

// docs/features/lazy-production-progress.md 3절의 재계산 알고리즘. 순수 함수 -
// "현재 시각"을 파라미터로 받으며 시스템 시계를 직접 호출하지 않는다. producingOrders는
// Aggregator::deriveProductionQueue()가 만든 PRODUCING 상태 큐(productionQueuedAt
// 오름차순)를 그대로 넘기면 된다.
RecalculationResult recalculateProductionProgress(
    const std::vector<Model::Order>& producingOrders,
    const std::vector<Model::Sample>& samples,
    std::chrono::system_clock::time_point now);

}  // namespace Domain
