// 반입 출처: Mission1/DataMonitor (src/Aggregator/StockStatus.cpp).
#include "StockStatus.h"

#include <algorithm>
#include <unordered_map>

namespace Aggregator {

namespace {

bool isPendingDemandStatus(const std::string& status) {
    return status == "RESERVED" || status == "CONFIRMED" || status == "PRODUCING";
}

}  // namespace

std::vector<StockStatus> evaluateStockStatus(const std::vector<Model::Sample>& samples,
                                              const std::vector<Model::Order>& orders) {
    std::unordered_map<std::string, int> pendingDemandBySampleId;
    for (const auto& order : orders) {
        if (isPendingDemandStatus(order.status)) {
            pendingDemandBySampleId[order.sampleId] += order.quantity;
        }
    }

    std::vector<StockStatus> result;
    result.reserve(samples.size());

    for (const auto& sample : samples) {
        StockStatus status;
        status.sampleId = sample.id;
        status.sampleName = sample.name;
        status.stockQty = sample.stockQty;

        const auto demandIt = pendingDemandBySampleId.find(sample.id);
        status.pendingDemandQty = (demandIt != pendingDemandBySampleId.end()) ? demandIt->second : 0;

        if (status.stockQty == 0) {
            status.state = StockState::Depleted;
            status.surplusRatioPercent = 0.0;
        } else {
            const double rawRatioPercent =
                (static_cast<double>(status.stockQty - status.pendingDemandQty) / status.stockQty) * 100.0;
            // 부족 상태에서도 여유율은 0 미만으로 내려가지 않도록 클램프한다
            // (음수는 "얼마나 부족한지"를 나타내지 않고 화면에서 오해를 줄 수 있음).
            status.surplusRatioPercent = std::max(0.0, rawRatioPercent);
            status.state = (status.pendingDemandQty > status.stockQty) ? StockState::Low : StockState::Sufficient;
        }

        result.push_back(status);
    }

    return result;
}

std::string toDisplayString(StockState state) {
    switch (state) {
        case StockState::Depleted:
            return "고갈";
        case StockState::Low:
            return "부족";
        case StockState::Sufficient:
            return "여유";
    }
    return "알수없음";
}

}  // namespace Aggregator
