#pragma once

// 1. 표준 라이브러리
#include <chrono>
#include <optional>
#include <string>

namespace Domain {

// ISO8601("YYYY-MM-DDTHH:MM:SS") 문자열 <-> time_point 순수 변환 함수. 시스템 시계를
// 직접 호출하지 않는다 - "현재 시각"은 항상 호출자가 파라미터로 주입한다
// (docs/features/lazy-production-progress.md 3-6절, docs/SPEC.md ADR-002).
//
// UTC 기준으로 변환한다(로컬 시간대에 의존하면 실행 환경/DST에 따라 저장된 시각의
// 의미가 달라지므로, 저장 포맷은 항상 UTC로 고정한다).

// time_point를 "YYYY-MM-DDTHH:MM:SS" 문자열로 포맷한다(초 단위 절삭).
std::string toIso8601(std::chrono::system_clock::time_point tp);

// "YYYY-MM-DDTHH:MM:SS" 문자열을 time_point로 파싱한다. 형식이 맞지 않거나 뒤에
// 남는 문자가 있으면 std::nullopt를 반환한다(예외를 던지지 않는다).
std::optional<std::chrono::system_clock::time_point> parseIso8601(const std::string& text);

}  // namespace Domain
