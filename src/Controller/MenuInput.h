#pragma once

// 1. 표준 라이브러리
#include <cstddef>
#include <optional>
#include <string>

namespace Controller {

// 콘솔 입력 문자열을 정수로 해석하는 공용 순수 함수 모음(docs/PLAN.md Phase 9).
// 여러 Controller(MainMenuController/SampleManagementController/
// OrderIntakeController/OrderApprovalController/ShipmentReleaseController)에
// 거의 동일하게 중복되어 있던 "std::stoi + 전체 소비 검사 + try/catch로 예외를
// 값 없음으로 변환" 관용구를 하나로 통합한다. 콘솔/모델 의존이 전혀 없는 UI
// 입력 파싱 유틸이라 Domain이 아닌 Controller 계층에 둔다.

// 임의의 정수를 파싱한다(범위 제한 없음). 숫자가 아니거나 일부만 소비되면
// std::nullopt.
std::optional<int> tryParseInt(const std::string& rawInput);

// minInclusive 이상의 정수만 허용한다(예: 수량 검증에 minInclusive=1).
std::optional<int> tryParseIntAtLeast(const std::string& rawInput, int minInclusive);

// 1-기반 목록 번호를 파싱한다. 숫자가 아니거나 [1, listSize] 범위를 벗어나면
// std::nullopt. 성공 시 0-기반 인덱스를 반환한다.
std::optional<std::size_t> tryParseListSelection(const std::string& rawInput, std::size_t listSize);

}  // namespace Controller
