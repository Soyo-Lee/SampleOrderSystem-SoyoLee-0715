// 1. 대응 헤더
#include "ShipmentReleaseController.h"

// 2. 표준 라이브러리
#include <exception>
#include <vector>

// 3. 프로젝트 헤더
#include "Controller/ShipmentReleaseDecision.h"
#include "Model/OrderStatus.h"

namespace Controller {

namespace {

std::vector<Model::Order> filterConfirmedOrders(const std::vector<Model::Order>& orders) {
    std::vector<Model::Order> confirmed;
    for (const auto& order : orders) {
        if (order.status == Model::OrderStatus::CONFIRMED) {
            confirmed.push_back(order);
        }
    }
    return confirmed;
}

// 1-기반 목록 번호(rawInput)를 파싱한다. 숫자가 아니거나 범위를 벗어나면 false.
bool tryParseSelection(const std::string& rawInput, std::size_t listSize, std::size_t& outIndex) {
    try {
        std::size_t consumed = 0;
        const int parsed = std::stoi(rawInput, &consumed);
        if (consumed != rawInput.size() || parsed < 1 || static_cast<std::size_t>(parsed) > listSize) {
            return false;
        }
        outIndex = static_cast<std::size_t>(parsed - 1);
        return true;
    } catch (const std::exception&) {
        return false;
    }
}

}  // namespace

ShipmentReleaseController::ShipmentReleaseController(Repository::OrderRepository& orderRepository,
    Repository::SampleRepository& sampleRepository, View::ShipmentReleaseView& view, std::function<std::string()> nowProvider)
    : orderRepository_(orderRepository), sampleRepository_(sampleRepository), view_(view), nowProvider_(std::move(nowProvider)) {
}

void ShipmentReleaseController::process() {
    const std::vector<Model::Order> confirmedOrders = filterConfirmedOrders(orderRepository_.findAll());
    if (confirmedOrders.empty()) {
        view_.showNoConfirmedOrders();
        return;
    }

    const std::vector<Model::Sample> samples = sampleRepository_.findAll();
    view_.showConfirmedOrders(confirmedOrders, samples);

    const std::string rawSelection = view_.promptOrderSelection();
    std::size_t index = 0;
    if (!tryParseSelection(rawSelection, confirmedOrders.size(), index)) {
        view_.showInvalidSelection();
        return;
    }

    const Model::Order& selectedOrder = confirmedOrders[index];
    const std::string releasedAt = nowProvider_();
    const Model::Order released = decideRelease(selectedOrder, releasedAt);
    orderRepository_.update(released);

    view_.showReleaseResult(released.orderId, released.quantity, releasedAt);
}

}  // namespace Controller
