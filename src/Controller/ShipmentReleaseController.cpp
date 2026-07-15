// 1. 대응 헤더
#include "ShipmentReleaseController.h"

// 2. 표준 라이브러리
#include <vector>

// 3. 프로젝트 헤더
#include "Controller/MenuInput.h"
#include "Controller/ShipmentReleaseDecision.h"
#include "Model/OrderFilter.h"
#include "Model/OrderStatus.h"

namespace Controller {

ShipmentReleaseController::ShipmentReleaseController(Repository::OrderRepository& orderRepository,
    Repository::SampleRepository& sampleRepository, View::ShipmentReleaseView& view, std::function<std::string()> nowProvider)
    : orderRepository_(orderRepository), sampleRepository_(sampleRepository), view_(view), nowProvider_(std::move(nowProvider)) {
}

void ShipmentReleaseController::process() {
    const std::vector<Model::Order> confirmedOrders = Model::filterByStatus(orderRepository_.findAll(), Model::OrderStatus::CONFIRMED);
    if (confirmedOrders.empty()) {
        view_.showNoConfirmedOrders();
        return;
    }

    const std::vector<Model::Sample> samples = sampleRepository_.findAll();
    view_.showConfirmedOrders(confirmedOrders, samples);

    const std::string rawSelection = view_.promptOrderSelection();
    const auto index = tryParseListSelection(rawSelection, confirmedOrders.size());
    if (!index.has_value()) {
        view_.showInvalidSelection();
        return;
    }

    const Model::Order& selectedOrder = confirmedOrders[index.value()];
    const std::string releasedAt = nowProvider_();
    const Model::Order released = decideRelease(selectedOrder, releasedAt);
    orderRepository_.update(released);

    view_.showReleaseResult(released.orderId, released.quantity, releasedAt);
}

}  // namespace Controller
