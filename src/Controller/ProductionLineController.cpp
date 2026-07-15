// 1. 대응 헤더
#include "ProductionLineController.h"

// 2. 표준 라이브러리
#include <algorithm>
#include <chrono>

// 3. 프로젝트 헤더
#include "Aggregator/ProductionQueue.h"
#include "Domain/ProductionProgressRecalculator.h"
#include "Domain/TimeUtil.h"
#include "Model/OrderStatus.h"

namespace Controller {

namespace {

// stillProducing(진행 중인 주문)에 대응하는 Order/Sample을 찾아 화면 표시용 구조체로
// 변환한다. i==0인 항목만 "현재 처리 중"으로 진행률을 보여준다(production-line.md 표시
// 예시 참고).
View::ProductionQueueItemDisplay toDisplayItem(const Domain::ProgressInfo& progress, std::size_t index,
                                                const std::vector<Model::Order>& orders,
                                                const std::vector<Model::Sample>& samples) {
    View::ProductionQueueItemDisplay item;
    item.orderId = progress.orderId;
    item.progressPercent = (index == 0) ? progress.progressPercent : -1;
    item.expectedCompletionDisplay = Domain::toIso8601(progress.expectedCompletionAt);

    const auto orderIt = std::find_if(orders.begin(), orders.end(),
                                       [&](const Model::Order& o) { return o.orderId == progress.orderId; });
    if (orderIt != orders.end()) {
        item.quantity = orderIt->actualProductionQty.value_or(0);

        const auto sampleIt = std::find_if(samples.begin(), samples.end(),
                                            [&](const Model::Sample& s) { return s.id == orderIt->sampleId; });
        if (sampleIt != samples.end()) {
            item.sampleName = sampleIt->name;
        }
    }
    return item;
}

}  // namespace

ProductionLineController::ProductionLineController(Repository::OrderRepository& orderRepository,
                                                     Repository::SampleRepository& sampleRepository,
                                                     View::ProductionLineView& view)
    : orderRepository_(orderRepository), sampleRepository_(sampleRepository), view_(view) {
}

void ProductionLineController::run() {
    const std::vector<Model::Order> orders = orderRepository_.findAll();
    const std::vector<Model::Order> producing = Aggregator::deriveProductionQueue(orders);
    const std::vector<Model::Sample> samples = sampleRepository_.findAll();

    // 실제 시스템 시계 호출은 이 컨트롤러 계층에서만 이루어진다(순수 재계산 함수는
    // "현재 시각"을 파라미터로만 받는다 - docs/features/lazy-production-progress.md).
    const auto now = std::chrono::system_clock::now();
    const Domain::RecalculationResult result = Domain::recalculateProductionProgress(producing, samples, now);

    for (const auto& order : result.updatedOrders) {
        if (order.status == Model::OrderStatus::CONFIRMED) {
            orderRepository_.update(order);
        }
    }
    for (const auto& sample : result.updatedSamples) {
        sampleRepository_.update(sample);
    }

    if (result.stillProducing.empty()) {
        view_.showEmptyQueue();
        return;
    }

    std::vector<View::ProductionQueueItemDisplay> items;
    items.reserve(result.stillProducing.size());
    for (std::size_t i = 0; i < result.stillProducing.size(); ++i) {
        items.push_back(toDisplayItem(result.stillProducing[i], i, result.updatedOrders, result.updatedSamples));
    }
    view_.showQueue(items);
}

}  // namespace Controller
