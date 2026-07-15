// 1. 대응 헤더
#include "MainMenuController.h"

// 2. 표준 라이브러리
#include <exception>
#include <ios>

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

MainMenuController::MainMenuController(View::MainMenuView& view) : view_(view) {
}

void MainMenuController::run() {
    bool running = true;
    while (running) {
        try {
            view_.showMainMenu();
            const std::string rawChoice = view_.promptMainMenuChoice();

            switch (parseMenuChoice(rawChoice)) {
                case MenuChoice::SAMPLE_MANAGEMENT:
                    view_.showNotImplemented("시료 관리");
                    break;
                case MenuChoice::ORDER_INTAKE:
                    view_.showNotImplemented("시료 주문");
                    break;
                case MenuChoice::APPROVAL_REJECTION:
                    view_.showNotImplemented("승인/거절");
                    break;
                case MenuChoice::MONITORING:
                    view_.showNotImplemented("모니터링");
                    break;
                case MenuChoice::PRODUCTION_LINE:
                    view_.showNotImplemented("생산 라인");
                    break;
                case MenuChoice::SHIPMENT_RELEASE:
                    view_.showNotImplemented("출고");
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
