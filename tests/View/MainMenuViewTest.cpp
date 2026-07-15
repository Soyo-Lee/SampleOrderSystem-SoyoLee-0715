// docs/PLAN.md Phase 0: ConsoleMVC 골격을 7개 메뉴(시료 관리/시료 주문/승인·거절/
// 모니터링/생산 라인/출고/메인)에 맞게 일반화한 View의 얇은 뼈대. TDD Red 단계 —
// 이 테스트는 MainMenuView.h/.cpp가 구현되기 전에 먼저 작성한다.
#include <gtest/gtest.h>

#include "TestSupport/FakeConsoleIO.h"
#include "View/MainMenuView.h"

using TestSupport::FakeConsoleIO;
using View::MainMenuView;

// AC: 메인 메뉴에는 6개 업무 메뉴(시료 관리/시료 주문/승인·거절/모니터링/생산 라인/
// 출고)와 종료(0) 항목이 모두 표시된다.
TEST(MainMenuViewTest, ShowMainMenuListsAllSevenItems) {
    FakeConsoleIO io;
    MainMenuView view(io);

    view.showMainMenu(/*sampleCount=*/0, /*totalStockQty=*/0, /*totalOrderCount=*/0, /*producingCount=*/0);

    const std::string& output = io.allOutput();
    EXPECT_NE(output.find("시료 관리"), std::string::npos);
    EXPECT_NE(output.find("시료 주문"), std::string::npos);
    EXPECT_NE(output.find("승인"), std::string::npos);
    EXPECT_NE(output.find("모니터링"), std::string::npos);
    EXPECT_NE(output.find("생산 라인"), std::string::npos);
    EXPECT_NE(output.find("출고"), std::string::npos);
    EXPECT_NE(output.find("종료"), std::string::npos);
}

// AC: 실행 시 요약 정보(등록 시료 종수/총 재고/전체 주문 건수/생산라인 대기
// 건수)가 실제 데이터와 일치하게 표시된다.
TEST(MainMenuViewTest, ShowMainMenuDisplaysSummaryInfo) {
    FakeConsoleIO io;
    MainMenuView view(io);

    view.showMainMenu(/*sampleCount=*/7, /*totalStockQty=*/250, /*totalOrderCount=*/12, /*producingCount=*/4);

    const std::string& output = io.allOutput();
    EXPECT_NE(output.find("7종"), std::string::npos);
    EXPECT_NE(output.find("250 ea"), std::string::npos);
    EXPECT_NE(output.find("12건"), std::string::npos);
    EXPECT_NE(output.find("4건 대기"), std::string::npos);
}

TEST(MainMenuViewTest, PromptMainMenuChoiceReturnsRawInput) {
    FakeConsoleIO io;
    io.enqueueInput("3");
    MainMenuView view(io);

    const std::string choice = view.promptMainMenuChoice();

    EXPECT_EQ(choice, "3");
}

TEST(MainMenuViewTest, ShowInvalidInputMessageMentionsInvalidInput) {
    FakeConsoleIO io;
    MainMenuView view(io);

    view.showInvalidInputMessage();

    EXPECT_NE(io.allOutput().find("잘못된 입력"), std::string::npos);
}

TEST(MainMenuViewTest, ShowGoodbyeMentionsExit) {
    FakeConsoleIO io;
    MainMenuView view(io);

    view.showGoodbye();

    EXPECT_NE(io.allOutput().find("종료"), std::string::npos);
}
