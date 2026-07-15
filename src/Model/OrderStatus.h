#pragma once

// 1. 표준 라이브러리
#include <string>

namespace Model {

// docs/SPEC.md 2.3절 주문 상태값. Order::status는 Phase 0에서 std::string으로
// 이식되어 Aggregator(OrderStatusSummary/StockStatus)가 이미 문자열 비교로 구현돼
// 있으므로(하위 호환 유지), 여기서는 C++ enum으로 바꾸지 않고 유효 문자열 집합을
// 이 헤더에서 고정(freeze)한다 - Phase 1 완료 시점의 필드/값 확정 원칙(docs/PLAN.md).
namespace OrderStatus {

constexpr const char* RESERVED = "RESERVED";
constexpr const char* REJECTED = "REJECTED";
constexpr const char* PRODUCING = "PRODUCING";
constexpr const char* CONFIRMED = "CONFIRMED";
constexpr const char* RELEASED = "RELEASED";

// status가 위 5가지 값 중 하나와 정확히 일치하는지 확인한다.
bool isValid(const std::string& status);

}  // namespace OrderStatus
}  // namespace Model
