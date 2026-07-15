// 1. 대응 헤더
#include "ProductionQueue.h"

// 2. 표준 라이브러리
#include <algorithm>

// 3. 프로젝트 헤더
#include "Model/OrderStatus.h"

namespace Aggregator {

std::vector<Model::Order> deriveProductionQueue(const std::vector<Model::Order>& orders) {
    std::vector<Model::Order> queue;
    for (const auto& order : orders) {
        if (order.status == Model::OrderStatus::PRODUCING) {
            queue.push_back(order);
        }
    }

    // ISO8601(YYYY-MM-DDTHH:MM:SS) 문자열은 사전식 정렬이 곧 시간순 정렬과 같다.
    // productionQueuedAt이 없는(방어적 상황) 항목은 빈 문자열로 취급해 맨 앞에 둔다.
    std::stable_sort(queue.begin(), queue.end(), [](const Model::Order& a, const Model::Order& b) {
        const std::string& queuedAtA = a.productionQueuedAt.value_or("");
        const std::string& queuedAtB = b.productionQueuedAt.value_or("");
        return queuedAtA < queuedAtB;
    });

    return queue;
}

}  // namespace Aggregator
