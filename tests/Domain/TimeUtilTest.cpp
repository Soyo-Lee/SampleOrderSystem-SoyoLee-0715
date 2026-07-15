// docs/features/lazy-production-progress.md 3-6절: "현재 시각"을 파라미터로 받는
// 순수 재계산 함수가 ISO8601 문자열(productionQueuedAt 등)과 time_point를 오가야
// 하므로, 그 전제가 되는 순수 변환 유틸을 먼저 검증한다(시스템 시계 호출 없음).
#include <chrono>
#include <string>

#include <gtest/gtest.h>

#include "Domain/TimeUtil.h"

using namespace std::chrono;

namespace {

// UTC 기준(std::chrono::sys_days)으로 만든 time_point는 로컬 시간대와 무관하게
// 항상 같은 값이므로, 테스트 환경의 시간대에 의존하지 않는다.
system_clock::time_point makeUtcTimePoint(int year, unsigned month, unsigned day, int hour, int minute, int second) {
    return sys_days{std::chrono::year{year} / month / day} + std::chrono::hours{hour} +
           std::chrono::minutes{minute} + std::chrono::seconds{second};
}

}  // namespace

TEST(TimeUtilTest, FormatsTimePointAsIso8601String) {
    const auto tp = makeUtcTimePoint(2026, 7, 15, 9, 32, 0);

    EXPECT_EQ(Domain::toIso8601(tp), "2026-07-15T09:32:00");
}

TEST(TimeUtilTest, ParsesValidIso8601StringToSameTimePoint) {
    const auto expected = makeUtcTimePoint(2026, 7, 15, 9, 32, 0);

    const auto parsed = Domain::parseIso8601("2026-07-15T09:32:00");

    ASSERT_TRUE(parsed.has_value());
    EXPECT_EQ(*parsed, expected);
}

TEST(TimeUtilTest, RoundTripsFormatThenParse) {
    const auto original = makeUtcTimePoint(2026, 1, 1, 0, 0, 5);

    const std::string formatted = Domain::toIso8601(original);
    const auto parsed = Domain::parseIso8601(formatted);

    ASSERT_TRUE(parsed.has_value());
    EXPECT_EQ(*parsed, original);
}

TEST(TimeUtilTest, ReturnsNulloptForMalformedString) {
    EXPECT_FALSE(Domain::parseIso8601("").has_value());
    EXPECT_FALSE(Domain::parseIso8601("2026/07/15 09:32:00").has_value());
    EXPECT_FALSE(Domain::parseIso8601("2026-07-15T09:32:00-extra").has_value());
    EXPECT_FALSE(Domain::parseIso8601("not-a-date").has_value());
}
