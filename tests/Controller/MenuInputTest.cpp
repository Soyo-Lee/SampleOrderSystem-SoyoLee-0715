// docs/PLAN.md Phase 9: 정수 파싱 관용구 통합. TDD Red 단계 — 구현 전에
// 먼저 작성한다(doc_temp/refactoring_check.md 2.1절 근거).
#include <gtest/gtest.h>

#include "Controller/MenuInput.h"

using Controller::tryParseInt;
using Controller::tryParseIntAtLeast;
using Controller::tryParseListSelection;

TEST(MenuInputTest, TryParseIntAcceptsPlainInteger) {
    const auto result = tryParseInt("42");

    ASSERT_TRUE(result.has_value());
    EXPECT_EQ(result.value(), 42);
}

TEST(MenuInputTest, TryParseIntAcceptsNegativeInteger) {
    const auto result = tryParseInt("-7");

    ASSERT_TRUE(result.has_value());
    EXPECT_EQ(result.value(), -7);
}

TEST(MenuInputTest, TryParseIntRejectsNonNumeric) {
    EXPECT_FALSE(tryParseInt("abc").has_value());
}

TEST(MenuInputTest, TryParseIntRejectsPartiallyConsumedInput) {
    EXPECT_FALSE(tryParseInt("12ea").has_value());
}

TEST(MenuInputTest, TryParseIntRejectsEmptyString) {
    EXPECT_FALSE(tryParseInt("").has_value());
}

TEST(MenuInputTest, TryParseIntAtLeastAcceptsValueAtBoundary) {
    const auto result = tryParseIntAtLeast("1", /*minInclusive=*/1);

    ASSERT_TRUE(result.has_value());
    EXPECT_EQ(result.value(), 1);
}

TEST(MenuInputTest, TryParseIntAtLeastRejectsValueBelowMinimum) {
    EXPECT_FALSE(tryParseIntAtLeast("0", /*minInclusive=*/1).has_value());
    EXPECT_FALSE(tryParseIntAtLeast("-5", /*minInclusive=*/1).has_value());
}

TEST(MenuInputTest, TryParseIntAtLeastRejectsNonNumeric) {
    EXPECT_FALSE(tryParseIntAtLeast("abc", /*minInclusive=*/1).has_value());
}

TEST(MenuInputTest, TryParseListSelectionAcceptsValidRange) {
    const auto result = tryParseListSelection("1", /*listSize=*/3);

    ASSERT_TRUE(result.has_value());
    EXPECT_EQ(result.value(), 0u);  // 0-기반 인덱스

    const auto lastResult = tryParseListSelection("3", /*listSize=*/3);
    ASSERT_TRUE(lastResult.has_value());
    EXPECT_EQ(lastResult.value(), 2u);
}

TEST(MenuInputTest, TryParseListSelectionRejectsZero) {
    EXPECT_FALSE(tryParseListSelection("0", /*listSize=*/3).has_value());
}

TEST(MenuInputTest, TryParseListSelectionRejectsOutOfRange) {
    EXPECT_FALSE(tryParseListSelection("4", /*listSize=*/3).has_value());
}

TEST(MenuInputTest, TryParseListSelectionRejectsNonNumeric) {
    EXPECT_FALSE(tryParseListSelection("abc", /*listSize=*/3).has_value());
}

TEST(MenuInputTest, TryParseListSelectionRejectsPartiallyConsumedInput) {
    EXPECT_FALSE(tryParseListSelection("1ea", /*listSize=*/3).has_value());
}
