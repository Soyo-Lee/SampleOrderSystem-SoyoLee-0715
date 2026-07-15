#pragma once

// 1. 표준 라이브러리
#include <string>

// 2. 프로젝트 헤더
#include "Model/Order.h"

namespace Controller {

// CONFIRMED 주문을 출고 처리할 때의 판정 결과를 계산한다
// (docs/features/shipment-release.md). 상태를 RELEASED로 전환하고, releasedAt에
// 출고 처리 시각을 기록한다(재실행 후에도 값이 남도록 영속화, docs/SPEC.md 2.2절).
// releasedAt은 호출자가 주입한 "현재 시각"을 그대로 사용한다 - 시스템 시계를
// 직접 호출하지 않는다(docs/SPEC.md ADR-002).
// Precondition: order.status == CONFIRMED.
Model::Order decideRelease(const Model::Order& order, const std::string& releasedAt);

}  // namespace Controller
