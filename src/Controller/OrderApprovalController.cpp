// 1. 대응 헤더
#include "OrderApprovalController.h"

// 2. 표준 라이브러리
#include <cctype>
#include <exception>
#include <vector>

// 3. 프로젝트 헤더
#include "Controller/OrderApprovalDecision.h"
#include "Domain/ProductionCalculator.h"
#include "Model/OrderStatus.h"

namespace Controller {

namespace {

std::vector<Model::Order> filterReservedOrders(const std::vector<Model::Order>& orders) {
    std::vector<Model::Order> reserved;
    for (const auto& order : orders) {
        if (order.status == Model::OrderStatus::RESERVED) {
            reserved.push_back(order);
        }
    }
    return reserved;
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

bool isApproveChoice(const std::string& rawInput) {
    return rawInput.size() == 1 && std::toupper(static_cast<unsigned char>(rawInput[0])) == 'Y';
}

bool isRejectChoice(const std::string& rawInput) {
    return rawInput.size() == 1 && std::toupper(static_cast<unsigned char>(rawInput[0])) == 'N';
}

}  // namespace

OrderApprovalController::OrderApprovalController(Repository::OrderRepository& orderRepository,
    Repository::SampleRepository& sampleRepository, View::OrderApprovalView& view, std::function<std::string()> nowProvider)
    : orderRepository_(orderRepository), sampleRepository_(sampleRepository), view_(view), nowProvider_(std::move(nowProvider)) {
}

void OrderApprovalController::process() {
    const std::vector<Model::Order> reservedOrders = filterReservedOrders(orderRepository_.findAll());
    if (reservedOrders.empty()) {
        view_.showNoReservedOrders();
        return;
    }

    const std::vector<Model::Sample> samples = sampleRepository_.findAll();
    view_.showReservedOrders(reservedOrders, samples);

    const std::string rawSelection = view_.promptOrderSelection();
    std::size_t index = 0;
    if (!tryParseSelection(rawSelection, reservedOrders.size(), index)) {
        view_.showInvalidSelection();
        return;
    }

    const Model::Order& selectedOrder = reservedOrders[index];
    const auto sampleOpt = sampleRepository_.findById(selectedOrder.sampleId);
    if (!sampleOpt.has_value()) {
        view_.showInvalidSelection();
        return;
    }
    const Model::Sample& sample = sampleOpt.value();

    const int shortageQty = selectedOrder.quantity - sample.stockQty;
    if (shortageQty <= 0) {
        view_.showSufficientStock(sample.name, sample.stockQty, selectedOrder.quantity);
    } else {
        const Domain::ProductionPlan plan =
            Domain::calculateProductionPlan(selectedOrder.quantity, sample.stockQty, sample.yield, sample.avgProductionTimeMin);
        view_.showInsufficientStock(
            sample.name, sample.stockQty, selectedOrder.quantity, shortageQty, plan.actualProductionQty, plan.totalProductionTimeMin);
    }

    std::string rawDecision = view_.promptApproveOrReject();
    while (!isApproveChoice(rawDecision) && !isRejectChoice(rawDecision)) {
        view_.showInvalidDecision();
        rawDecision = view_.promptApproveOrReject();
    }

    if (isRejectChoice(rawDecision)) {
        const Model::Order rejected = decideRejection(selectedOrder);
        orderRepository_.update(rejected);
        view_.showRejectedResult(rejected.orderId);
        return;
    }

    const ApprovalOutcome outcome = decideApproval(selectedOrder, sample, nowProvider_());
    orderRepository_.update(outcome.updatedOrder);
    sampleRepository_.update(outcome.updatedSample);

    if (outcome.updatedOrder.status == Model::OrderStatus::CONFIRMED) {
        view_.showConfirmedResult(outcome.updatedOrder.orderId);
    } else {
        view_.showProducingResult(outcome.updatedOrder.orderId, outcome.updatedOrder.actualProductionQty.value_or(0));
    }
}

}  // namespace Controller
