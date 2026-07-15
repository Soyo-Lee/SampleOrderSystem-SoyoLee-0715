// 1. 대응 헤더
#include "MonitoringController.h"

// 3. 프로젝트 헤더
#include "Aggregator/OrderStatusSummary.h"
#include "Aggregator/StockStatus.h"

namespace Controller {

MonitoringController::MonitoringController(
    Repository::OrderRepository& orderRepository, Repository::SampleRepository& sampleRepository, View::MonitoringView& view)
    : orderRepository_(orderRepository), sampleRepository_(sampleRepository), view_(view) {
}

void MonitoringController::process() {
    const std::vector<Model::Order> orders = orderRepository_.findAll();
    const std::vector<Model::Sample> samples = sampleRepository_.findAll();

    const Aggregator::OrderStatusSummary summary = Aggregator::summarizeOrderStatus(orders);
    const std::vector<Aggregator::StockStatus> stockStatuses = Aggregator::evaluateStockStatus(samples, orders);

    view_.showOrderStatusSummary(summary);
    view_.showStockStatus(stockStatuses);
}

}  // namespace Controller
