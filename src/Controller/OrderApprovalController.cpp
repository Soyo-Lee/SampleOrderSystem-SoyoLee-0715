// 1. 대응 헤더
#include "OrderApprovalController.h"

// 2. 표준 라이브러리
#include <cctype>
#include <vector>

// 3. 프로젝트 헤더
#include "Controller/MenuInput.h"
#include "Controller/OrderApprovalDecision.h"
#include "Domain/ProductionCalculator.h"
#include "Model/OrderFilter.h"
#include "Model/OrderStatus.h"

namespace Controller {

namespace {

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
    const std::vector<Model::Order> reservedOrders = Model::filterByStatus(orderRepository_.findAll(), Model::OrderStatus::RESERVED);
    if (reservedOrders.empty()) {
        view_.showNoReservedOrders();
        return;
    }

    const std::vector<Model::Sample> samples = sampleRepository_.findAll();
    view_.showReservedOrders(reservedOrders, samples);

    const std::string rawSelection = view_.promptOrderSelection();
    const auto index = tryParseListSelection(rawSelection, reservedOrders.size());
    if (!index.has_value()) {
        view_.showInvalidSelection();
        return;
    }

    const Model::Order& selectedOrder = reservedOrders[index.value()];
    const auto sampleOpt = sampleRepository_.findById(selectedOrder.sampleId);
    if (!sampleOpt.has_value()) {
        view_.showInvalidSelection();
        return;
    }
    const Model::Sample& sample = sampleOpt.value();

    reportStockStatus(selectedOrder, sample);
    const std::string rawDecision = resolveApprovalDecision();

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

void OrderApprovalController::reportStockStatus(const Model::Order& order, const Model::Sample& sample) const {
    const int shortageQty = order.quantity - sample.stockQty;
    if (shortageQty <= 0) {
        view_.showSufficientStock(sample.name, sample.stockQty, order.quantity);
        return;
    }

    const Domain::ProductionPlan plan =
        Domain::calculateProductionPlan(order.quantity, sample.stockQty, sample.yield, sample.avgProductionTimeMin);
    view_.showInsufficientStock(
        {sample.name, sample.stockQty, order.quantity, shortageQty, plan.actualProductionQty, plan.totalProductionTimeMin});
}

std::string OrderApprovalController::resolveApprovalDecision() const {
    std::string rawDecision = view_.promptApproveOrReject();
    while (!isApproveChoice(rawDecision) && !isRejectChoice(rawDecision)) {
        view_.showInvalidDecision();
        rawDecision = view_.promptApproveOrReject();
    }
    return rawDecision;
}

}  // namespace Controller
