// docs/PLAN.md Phase 9: findSampleName 통합. TDD Red 단계 — 구현 전에 먼저
// 작성한다(doc_temp/refactoring_check.md 2.1절(C) 근거).
#include <gtest/gtest.h>

#include "View/SampleLookup.h"

namespace {

std::vector<Model::Sample> makeSamples() {
    Model::Sample s1;
    s1.id = "SMP-001";
    s1.name = "실리콘 웨이퍼-8인치";
    Model::Sample s2;
    s2.id = "SMP-002";
    s2.name = "포토레지스트-PR7";
    return {s1, s2};
}

}  // namespace

TEST(SampleLookupTest, FindSampleNameReturnsMatchingName) {
    const auto samples = makeSamples();

    EXPECT_EQ(View::findSampleName(samples, "SMP-002"), "포토레지스트-PR7");
}

TEST(SampleLookupTest, FindSampleNameReturnsFallbackWhenNotFound) {
    const auto samples = makeSamples();

    EXPECT_EQ(View::findSampleName(samples, "SMP-999"), "(알 수 없는 시료)");
}

TEST(SampleLookupTest, FindSampleNameReturnsFallbackForEmptySampleList) {
    EXPECT_EQ(View::findSampleName({}, "SMP-001"), "(알 수 없는 시료)");
}
