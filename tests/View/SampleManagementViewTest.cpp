// docs/features/sample-management.md Acceptance Criteria 대응 View. TDD Red
// 단계 — SampleManagementView.cpp가 실제 화면을 출력하기 전에 먼저 작성한다.
#include <gtest/gtest.h>

#include "Model/Sample.h"
#include "TestSupport/FakeConsoleIO.h"
#include "View/SampleManagementView.h"

using TestSupport::FakeConsoleIO;
using View::SampleManagementView;

namespace {

Model::Sample makeSample(std::string id, std::string name, double avgTime, double yield, int stockQty) {
    Model::Sample sample;
    sample.id = std::move(id);
    sample.name = std::move(name);
    sample.avgProductionTimeMin = avgTime;
    sample.yield = yield;
    sample.stockQty = stockQty;
    return sample;
}

}  // namespace

TEST(SampleManagementViewTest, ShowMenuListsRegisterListSearchAndBack) {
    FakeConsoleIO io;
    SampleManagementView view(io);

    view.showMenu();

    const std::string& output = io.allOutput();
    EXPECT_NE(output.find("등록"), std::string::npos);
    EXPECT_NE(output.find("목록"), std::string::npos);
    EXPECT_NE(output.find("검색"), std::string::npos);
}

TEST(SampleManagementViewTest, PromptMenuChoiceReturnsRawInput) {
    FakeConsoleIO io;
    io.enqueueInput("2");
    SampleManagementView view(io);

    EXPECT_EQ(view.promptMenuChoice(), "2");
}

// AC: 시료가 하나도 없어도 예외 없이 "등록된 시료 없음"을 안내한다.
TEST(SampleManagementViewTest, ShowSampleListWhenEmptyMentionsNoSamplesRegistered) {
    FakeConsoleIO io;
    SampleManagementView view(io);

    view.showSampleList({});

    EXPECT_NE(io.allOutput().find("등록된 시료 없음"), std::string::npos);
}

// AC: 시료 목록 조회 시 현재 재고 수량이 함께 표시된다.
TEST(SampleManagementViewTest, ShowSampleListIncludesIdNameAndStockQty) {
    FakeConsoleIO io;
    SampleManagementView view(io);
    const std::vector<Model::Sample> samples = {
        makeSample("S-001", "실리콘 웨이퍼-8인치", 0.5, 0.92, 480),
    };

    view.showSampleList(samples);

    const std::string& output = io.allOutput();
    EXPECT_NE(output.find("S-001"), std::string::npos);
    EXPECT_NE(output.find("실리콘 웨이퍼-8인치"), std::string::npos);
    EXPECT_NE(output.find("480"), std::string::npos);
}

TEST(SampleManagementViewTest, ShowRegisterSuccessMentionsSampleId) {
    FakeConsoleIO io;
    SampleManagementView view(io);
    const Model::Sample sample = makeSample("S-010", "테스트 시료", 1.0, 0.9, 0);

    view.showRegisterSuccess(sample);

    EXPECT_NE(io.allOutput().find("S-010"), std::string::npos);
}

TEST(SampleManagementViewTest, ShowDuplicateIdErrorMentionsId) {
    FakeConsoleIO io;
    SampleManagementView view(io);

    view.showDuplicateIdError("S-010");

    const std::string& output = io.allOutput();
    EXPECT_NE(output.find("S-010"), std::string::npos);
    EXPECT_NE(output.find("중복"), std::string::npos);
}

// AC: 검색 결과가 없어도 예외 없이 안내한다.
TEST(SampleManagementViewTest, ShowSearchResultsWhenEmptyDoesNotThrowAndShowsMessage) {
    FakeConsoleIO io;
    SampleManagementView view(io);

    EXPECT_NO_THROW(view.showSearchResults({}));
    EXPECT_NE(io.allOutput().find("없"), std::string::npos);
}

TEST(SampleManagementViewTest, ShowInvalidInputMessageMentionsInvalidInput) {
    FakeConsoleIO io;
    SampleManagementView view(io);

    view.showInvalidInputMessage();

    EXPECT_NE(io.allOutput().find("잘못된 입력"), std::string::npos);
}
