// 1. 대응 헤더
#include "ProductionProgressRecalculator.h"

// 2. 표준 라이브러리
#include <algorithm>
#include <unordered_map>

// 3. 프로젝트 헤더
#include "Domain/TimeUtil.h"
#include "Model/OrderStatus.h"

namespace Domain {

namespace {

using Minutes = std::chrono::duration<double, std::ratio<60>>;

}  // namespace

RecalculationResult recalculateProductionProgress(const std::vector<Model::Order>& producingOrders,
                                                   const std::vector<Model::Sample>& samples,
                                                   std::chrono::system_clock::time_point now) {
    RecalculationResult result;
    result.updatedSamples = samples;

    if (producingOrders.empty()) {
        return result;
    }

    // FIFO 순서 보장. Aggregator::deriveProductionQueue()가 이미 정렬해 주지만, 이
    // 순수 함수 단독으로도 불변식을 지키기 위해 방어적으로 다시 정렬한다.
    std::vector<Model::Order> queue = producingOrders;
    std::stable_sort(queue.begin(), queue.end(), [](const Model::Order& a, const Model::Order& b) {
        return a.productionQueuedAt.value_or("") < b.productionQueuedAt.value_or("");
    });

    std::unordered_map<std::string, std::size_t> sampleIndexById;
    for (std::size_t i = 0; i < result.updatedSamples.size(); ++i) {
        sampleIndexById[result.updatedSamples[i].id] = i;
    }

    bool hasPreviousCompletion = false;
    std::chrono::system_clock::time_point previousCompletion{};

    for (const auto& order : queue) {
        // 방어적 처리: 승인 로직 버그로 재계산에 필요한 데이터가 없는 주문은 건드리지
        // 않고 그대로 결과에 남긴다(전체 재계산을 중단시키지 않는다).
        const auto sampleIt = sampleIndexById.find(order.sampleId);
        const bool hasRequiredData =
            order.actualProductionQty.has_value() && order.productionQueuedAt.has_value() && sampleIt != sampleIndexById.end();

        if (!hasRequiredData) {
            result.updatedOrders.push_back(order);
            continue;
        }

        const auto queuedAtOpt = parseIso8601(order.productionQueuedAt.value());
        if (!queuedAtOpt.has_value()) {
            result.updatedOrders.push_back(order);
            continue;
        }

        const Model::Sample& sample = result.updatedSamples[sampleIt->second];
        const int actualProductionQty = order.actualProductionQty.value();
        const double durationMin = sample.avgProductionTimeMin * static_cast<double>(actualProductionQty);
        const Minutes duration{durationMin};

        std::chrono::system_clock::time_point startTime = queuedAtOpt.value();
        if (hasPreviousCompletion && previousCompletion > startTime) {
            startTime = previousCompletion;
        }
        const std::chrono::system_clock::time_point completionTime =
            startTime + std::chrono::duration_cast<std::chrono::system_clock::duration>(duration);

        previousCompletion = completionTime;
        hasPreviousCompletion = true;

        if (now >= completionTime) {
            Model::Order updated = order;
            updated.status = Model::OrderStatus::CONFIRMED;
            result.updatedOrders.push_back(updated);
            result.updatedSamples[sampleIt->second].stockQty += actualProductionQty;
        } else {
            result.updatedOrders.push_back(order);

            double progress = 0.0;
            if (durationMin > 0.0) {
                const Minutes elapsed = std::chrono::duration_cast<Minutes>(now - startTime);
                progress = (elapsed.count() / durationMin) * 100.0;
            }
            progress = std::clamp(progress, 0.0, 100.0);

            ProgressInfo info;
            info.orderId = order.orderId;
            info.progressPercent = static_cast<int>(progress);
            info.expectedCompletionAt = completionTime;
            result.stillProducing.push_back(info);
        }
    }

    return result;
}

}  // namespace Domain
