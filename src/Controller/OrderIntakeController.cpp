// 1. 대응 헤더
#include "OrderIntakeController.h"

// 2. 표준 라이브러리
#include <algorithm>
#include <exception>
#include <iomanip>
#include <sstream>

// 3. 프로젝트 헤더
#include "Model/Order.h"
#include "Model/OrderStatus.h"

namespace Controller {

namespace {

// 1 이상의 정수인지 확인한다. "abc" 같은 비숫자, "0"/"-5" 같은 0 이하 값,
// "12ea"처럼 일부만 숫자인 값은 모두 거부한다.
bool tryParsePositiveInt(const std::string& raw, int& outValue) {
    try {
        std::size_t consumed = 0;
        const int parsed = std::stoi(raw, &consumed);
        if (consumed != raw.size() || parsed <= 0) {
            return false;
        }
        outValue = parsed;
        return true;
    } catch (const std::exception&) {
        return false;
    }
}

bool isYes(const std::string& raw) {
    return raw == "Y" || raw == "y";
}

}  // namespace

OrderIntakeController::OrderIntakeController(View::OrderIntakeView& view,
                                              Repository::SampleRepository& sampleRepository,
                                              Repository::OrderRepository& orderRepository,
                                              NowProvider nowProvider)
    : view_(view)
    , sampleRepository_(sampleRepository)
    , orderRepository_(orderRepository)
    , nowProvider_(std::move(nowProvider)) {
}

void OrderIntakeController::run() {
    view_.showHeader();

    const std::string sampleId = view_.promptSampleId();
    const auto sample = sampleRepository_.findById(sampleId);
    if (!sample.has_value()) {
        view_.showSampleNotFound(sampleId);
        return;
    }

    const std::string customerName = view_.promptCustomerName();
    const std::string quantityRaw = view_.promptQuantity();

    int quantity = 0;
    if (!tryParsePositiveInt(quantityRaw, quantity)) {
        view_.showInvalidQuantity();
        return;
    }

    view_.showConfirmation(*sample, customerName, quantity);
    const std::string choice = view_.promptConfirmChoice();
    if (!isYes(choice)) {
        view_.showCancelled();
        return;
    }

    const std::string now = nowProvider_();

    Model::Order order;
    order.orderId = generateOrderId(now);
    order.sampleId = sample->id;
    order.customerName = customerName;
    order.quantity = quantity;
    order.status = Model::OrderStatus::RESERVED;
    order.createdAt = now;

    orderRepository_.create(order);
    view_.showIntakeSuccess(order);
}

std::string OrderIntakeController::generateOrderId(const std::string& nowIso8601) const {
    // ISO8601 "YYYY-MM-DDTHH:MM:SS"에서 날짜 부분만 추출해 "YYYYMMDD"로 만든다.
    const std::string datePart = nowIso8601.substr(0, 4) + nowIso8601.substr(5, 2) + nowIso8601.substr(8, 2);
    const std::string prefix = "ORD-" + datePart + "-";

    int maxSeq = 0;
    for (const auto& order : orderRepository_.findAll()) {
        if (order.orderId.rfind(prefix, 0) == 0) {
            try {
                const int seq = std::stoi(order.orderId.substr(prefix.size()));
                maxSeq = std::max(maxSeq, seq);
            } catch (const std::exception&) {
                // prefix는 일치하지만 나머지가 숫자가 아닌 orderId는 무시한다.
            }
        }
    }

    std::ostringstream oss;
    oss << prefix << std::setw(4) << std::setfill('0') << (maxSeq + 1);
    return oss.str();
}

}  // namespace Controller
