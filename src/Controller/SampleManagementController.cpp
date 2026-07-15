// 1. 대응 헤더
#include "SampleManagementController.h"

// 2. 표준 라이브러리
#include <exception>
#include <ios>
#include <optional>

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

// 빈 문자열이면 std::nullopt, 그렇지 않으면 전체 문자열이 소비되는 경우에만 값을
// 반환한다(예: "1.0x" 같은 부분 파싱은 실패로 취급).
std::optional<double> tryParseDouble(const std::string& raw) {
    if (raw.empty()) {
        return std::nullopt;
    }
    try {
        std::size_t consumed = 0;
        const double parsed = std::stod(raw, &consumed);
        if (consumed != raw.size()) {
            return std::nullopt;
        }
        return parsed;
    } catch (const std::exception&) {
        return std::nullopt;
    }
}

std::optional<int> tryParseInt(const std::string& raw) {
    if (raw.empty()) {
        return std::nullopt;
    }
    try {
        std::size_t consumed = 0;
        const int parsed = std::stoi(raw, &consumed);
        if (consumed != raw.size()) {
            return std::nullopt;
        }
        return parsed;
    } catch (const std::exception&) {
        return std::nullopt;
    }
}

}  // namespace

SampleManagementController::SampleManagementController(View::SampleManagementView& view,
                                                         Repository::SampleRepository& repository)
    : view_(view), repository_(repository) {
}

void SampleManagementController::run() {
    bool running = true;
    while (running) {
        try {
            view_.showMenu();
            const std::string rawChoice = view_.promptMenuChoice();

            switch (parseMenuChoice(rawChoice)) {
                case MenuChoice::REGISTER:
                    handleRegister();
                    break;
                case MenuChoice::LIST:
                    handleList();
                    break;
                case MenuChoice::SEARCH:
                    handleSearch();
                    break;
                case MenuChoice::BACK:
                    running = false;
                    break;
                case MenuChoice::INVALID:
                    view_.showInvalidInputMessage();
                    break;
            }
        } catch (const std::ios_base::failure&) {
            // 표준 입력이 끊기면(EOF) 즉시 종료 처리로 전환한다
            // (View::IConsoleIO::readLine() 계약 참고, MainMenuController와 동일 규칙).
            running = false;
        }
    }
}

SampleManagementController::MenuChoice SampleManagementController::parseMenuChoice(
    const std::string& rawInput) const {
    int parsed = 0;
    if (!tryParseMenuNumber(rawInput, parsed)) {
        return MenuChoice::INVALID;
    }

    switch (parsed) {
        case 1: return MenuChoice::REGISTER;
        case 2: return MenuChoice::LIST;
        case 3: return MenuChoice::SEARCH;
        case 0: return MenuChoice::BACK;
        default: return MenuChoice::INVALID;
    }
}

void SampleManagementController::handleRegister() {
    const std::string id = view_.promptSampleId();

    // AC: 중복된 시료 ID로 등록을 시도하면 거부된다.
    if (repository_.findById(id).has_value()) {
        view_.showDuplicateIdError(id);
        return;
    }

    const std::string name = view_.promptSampleName();

    const auto avgTime = tryParseDouble(view_.promptAvgProductionTimeMin());
    if (!avgTime.has_value()) {
        view_.showInvalidNumberError("평균 생산시간");
        return;
    }

    const auto yield = tryParseDouble(view_.promptYield());
    if (!yield.has_value() || *yield < 0.0 || *yield > 1.0) {
        view_.showInvalidYieldError();
        return;
    }

    const std::string rawStockQty = view_.promptInitialStockQty();
    int stockQty = 0;
    if (!rawStockQty.empty()) {
        const auto parsedStockQty = tryParseInt(rawStockQty);
        if (!parsedStockQty.has_value()) {
            view_.showInvalidNumberError("초기 재고 수량");
            return;
        }
        stockQty = *parsedStockQty;
    }

    Model::Sample sample;
    sample.id = id;
    sample.name = name;
    sample.avgProductionTimeMin = *avgTime;
    sample.yield = *yield;
    sample.stockQty = stockQty;

    const Model::Sample created = repository_.create(sample);
    view_.showRegisterSuccess(created);
}

void SampleManagementController::handleList() {
    view_.showSampleList(repository_.findAll());
}

void SampleManagementController::handleSearch() {
    const std::string keyword = view_.promptSearchKeyword();
    const auto all = repository_.findAll();

    std::vector<Model::Sample> matched;
    for (const auto& sample : all) {
        if (sample.name.find(keyword) != std::string::npos) {
            matched.push_back(sample);
        }
    }

    view_.showSearchResults(matched);
}

}  // namespace Controller
