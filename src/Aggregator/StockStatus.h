// 반입 출처: Mission1/DataMonitor (src/Aggregator/StockStatus.h).
// docs/features/monitoring.md Acceptance Criteria: 시료별 재고 상태 판정 (순수 함수).
#pragma once

#include <string>
#include <vector>

#include "Model/Order.h"
#include "Model/Sample.h"

namespace Aggregator {

// 시료 재고 상태.
enum class StockState {
    Depleted,    // 고갈: stockQty == 0
    Low,         // 부족: stockQty > 0 이고 미출고 수요 > stockQty
    Sufficient,  // 여유: 그 외
};

// 시료 1건에 대한 재고 판정 결과.
struct StockStatus {
    std::string sampleId;
    std::string sampleName;
    int stockQty = 0;
    int pendingDemandQty = 0;
    StockState state = StockState::Sufficient;
    // 여유율(%). docs/features/monitoring.md에서 확정한 계산식:
    //   stockQty == 0 (고갈)                -> 0.0
    //   그 외                                -> (stockQty - pendingDemandQty) / stockQty * 100
    double surplusRatioPercent = 0.0;
};

// samples(재고)와 orders(미확정 수요: RESERVED+CONFIRMED+PRODUCING)를 조합해
// 시료별 재고 상태를 판정한다. samples가 비어 있으면 빈 목록을 반환한다(예외 없음).
std::vector<StockStatus> evaluateStockStatus(const std::vector<Model::Sample>& samples,
                                              const std::vector<Model::Order>& orders);

// StockState를 한글 표시 문자열("고갈"/"부족"/"여유")로 변환한다.
std::string toDisplayString(StockState state);

}  // namespace Aggregator
