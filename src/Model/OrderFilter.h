#pragma once

// 1. 표준 라이브러리
#include <string>
#include <vector>

// 2. 프로젝트 헤더
#include "Model/Order.h"

namespace Model {

// status와 일치하는 주문만 골라 반환한다(docs/PLAN.md Phase 9). 순서는
// 유지한다. OrderApprovalController(filterReservedOrders)/
// ShipmentReleaseController(filterConfirmedOrders)에 완전 동일하게 중복되어
// 있던 "상태값으로 목록 필터링" 로직을 통합한다(doc_temp/refactoring_check.md
// 2.1절(B) 근거). Aggregator::deriveProductionQueue(PRODUCING 필터 + 정렬)와
// 유사하지만 정렬을 포함하지 않는 더 일반적인 필터라 별도 함수로 둔다.
std::vector<Order> filterByStatus(const std::vector<Order>& orders, const std::string& status);

}  // namespace Model
