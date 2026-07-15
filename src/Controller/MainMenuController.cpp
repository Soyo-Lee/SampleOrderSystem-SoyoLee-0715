// 1. 대응 헤더
#include "MainMenuController.h"

// 2. 표준 라이브러리
#include <exception>
#include <ios>

// 3. 프로젝트 헤더
#include "Aggregator/OrderStatusSummary.h"

namespace Controller {

namespace {

bool tryParseMenuNumber(const std::string& raw, int& outValue) {
    try {
        std::size_t consumed = 0;
        const int parsed = std::stoi(raw, &consumed);
        if (consumed != raw.size()) {
            return false;
        }
        outValue = parsed;
        return true;
    } catch (const std::exception&) {
        return false;
    }
}

}  // namespace

MainMenuController::MainMenuController(View::MainMenuView& view, View::IConsoleIO& io,
    Repository::SampleRepository& sampleRepository, Repository::OrderRepository& orderRepository, NowProvider nowProvider)
    : view_(view)
    , sampleRepository_(sampleRepository)
    , orderRepository_(orderRepository)
    , sampleManagementView_(io)
    , sampleManagementController_(sampleManagementView_, sampleRepository_)
    , orderIntakeView_(io)
    , orderIntakeController_(orderIntakeView_, sampleRepository_, orderRepository_, nowProvider)
    , orderApprovalView_(io)
    , orderApprovalController_(orderRepository_, sampleRepository_, orderApprovalView_, nowProvider)
    , monitoringView_(io)
    , monitoringController_(orderRepository_, sampleRepository_, monitoringView_)
    , productionLineView_(io)
    , productionLineController_(orderRepository_, sampleRepository_, productionLineView_)
    , shipmentReleaseView_(io)
    , shipmentReleaseController_(orderRepository_, sampleRepository_, shipmentReleaseView_, nowProvider) {
}

void MainMenuController::run() {
    bool running = true;
    while (running) {
        try {
            const std::vector<Model::Sample> samples = sampleRepository_.findAll();
            const std::vector<Model::Order> orders = orderRepository_.findAll();

            int totalStockQty = 0;
            for (const auto& sample : samples) {
                totalStockQty += sample.stockQty;
            }
            const Aggregator::OrderStatusSummary statusSummary = Aggregator::summarizeOrderStatus(orders);

            view_.showMainMenu(static_cast<int>(samples.size()), totalStockQty, static_cast<int>(orders.size()),
                statusSummary.producingCount);
            const std::string rawChoice = view_.promptMainMenuChoice();

            switch (parseMenuChoice(rawChoice)) {
                case MenuChoice::SAMPLE_MANAGEMENT:
                    sampleManagementController_.run();
                    break;
                case MenuChoice::ORDER_INTAKE:
                    orderIntakeController_.run();
                    break;
                case MenuChoice::APPROVAL_REJECTION:
                    orderApprovalController_.process();
                    break;
                case MenuChoice::MONITORING:
                    monitoringController_.process();
                    break;
                case MenuChoice::PRODUCTION_LINE:
                    productionLineController_.run();
                    break;
                case MenuChoice::SHIPMENT_RELEASE:
                    shipmentReleaseController_.process();
                    break;
                case MenuChoice::EXIT:
                    view_.showGoodbye();
                    running = false;
                    break;
                case MenuChoice::INVALID:
                    view_.showInvalidInputMessage();
                    break;
            }
        } catch (const std::ios_base::failure&) {
            // 표준 입력이 끊기면(EOF) 어느 메뉴에서 대기 중이었든 즉시 종료
            // 처리로 전환한다 (IConsoleIO::readLine() 계약 참고).
            view_.showGoodbye();
            running = false;
        }
    }
}

MainMenuController::MenuChoice MainMenuController::parseMenuChoice(const std::string& rawInput) const {
    int parsed = 0;
    if (!tryParseMenuNumber(rawInput, parsed)) {
        return MenuChoice::INVALID;
    }

    switch (parsed) {
        case 1: return MenuChoice::SAMPLE_MANAGEMENT;
        case 2: return MenuChoice::ORDER_INTAKE;
        case 3: return MenuChoice::APPROVAL_REJECTION;
        case 4: return MenuChoice::MONITORING;
        case 5: return MenuChoice::PRODUCTION_LINE;
        case 6: return MenuChoice::SHIPMENT_RELEASE;
        case 0: return MenuChoice::EXIT;
        default: return MenuChoice::INVALID;
    }
}

}  // namespace Controller
