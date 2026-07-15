#pragma once

// 1. 표준 라이브러리
#include <string>

// 2. 프로젝트 헤더
#include "Model/Order.h"
#include "Model/Sample.h"

namespace Controller {

// 승인 판정 결과. 순수 함수(decideApproval)의 출력이며 파일 I/O를 하지 않는다 -
// 실제 영속화는 OrderApprovalController가 담당한다(계층 책임 분리).
struct ApprovalOutcome {
    Model::Order updatedOrder;
    Model::Sample updatedSample;
};

// RESERVED 주문을 승인할 때 대상 시료의 재고(stockQty)와 주문 수량(quantity)을
// 비교해 CONFIRMED/PRODUCING 전환 결과를 계산한다
// (docs/features/order-approval-rejection.md).
//   - 재고 충분(stockQty >= quantity): 재고에서 quantity만큼 차감, CONFIRMED.
//   - 재고 부족(stockQty < quantity): 부족분을 Domain::calculateProductionPlan
//     (Phase 1 공유 순수 함수, 그대로 재사용)으로 계산해 actualProductionQty에
//     기록, PRODUCING으로 전환. 기존 재고는 이 시점에 모두 소비된 것으로 간주해
//     0으로 만든다. productionQueuedAt은 nowIso8601로 기록한다
//     (docs/features/lazy-production-progress.md - 시스템 시계를 직접 호출하지
//     않고 호출자가 주입한 값을 그대로 사용).
// Precondition: order.status == RESERVED, order.sampleId == sample.id.
ApprovalOutcome decideApproval(const Model::Order& order, const Model::Sample& sample, const std::string& nowIso8601);

// RESERVED 주문을 거절한다. 재고/생산 큐에 영향 없이 상태만 REJECTED로 바꾼다.
// Precondition: order.status == RESERVED.
Model::Order decideRejection(const Model::Order& order);

}  // namespace Controller
