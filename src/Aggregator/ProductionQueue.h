#pragma once

// 1. 표준 라이브러리
#include <vector>

// 2. 프로젝트 헤더
#include "Model/Order.h"

namespace Aggregator {

// docs/SPEC.md 2.4절: 생산 큐는 별도 파일 없이 status == PRODUCING 인 Order를
// productionQueuedAt 오름차순(승인 시각순 FIFO)으로 정렬한 파생 뷰로 취급한다.
// 순수 함수 - 파일 I/O·시간 의존성이 없다.
std::vector<Model::Order> deriveProductionQueue(const std::vector<Model::Order>& orders);

}  // namespace Aggregator
