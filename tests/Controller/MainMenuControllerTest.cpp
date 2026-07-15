// docs/PLAN.md Phase 0: "메뉴 표시 -> 입력 처리 -> 상태 변경" 왕복 골격을 7개 메뉴에
// 맞게 일반화한 Controller의 얇은 뼈대. TDD Red 단계 — 구현 전에 먼저 작성한다.
#include <string>

#include <gtest/gtest.h>

#include "Controller/MainMenuController.h"
#include "TestSupport/FakeConsoleIO.h"
#include "View/MainMenuView.h"

using Controller::MainMenuController;
using TestSupport::FakeConsoleIO;
using View::MainMenuView;

namespace {

// FakeConsoleIO는 입력 큐가 비면 "0"(종료)을 반환하므로 run()이 항상 종료된다.
struct MainMenuControllerFixture {
    FakeConsoleIO io;
    MainMenuView view{ io };
    MainMenuController controller{ view };
};

}  // namespace

TEST(MainMenuControllerTest, ExitChoiceReturnsFromRun) {
    MainMenuControllerFixture fixture;
    fixture.io.enqueueInput("0");

    fixture.controller.run();  // 반환되지 않으면 테스트가 타임아웃/행으로 실패한다.

    SUCCEED();
}

TEST(MainMenuControllerTest, NonNumericInputShowsInvalidMessageAndContinues) {
    MainMenuControllerFixture fixture;
    fixture.io.enqueueInput("abc");
    fixture.io.enqueueInput("0");

    fixture.controller.run();

    EXPECT_NE(fixture.io.allOutput().find("잘못된 입력"), std::string::npos);
    EXPECT_NE(fixture.io.allOutput().find("종료"), std::string::npos);
}

TEST(MainMenuControllerTest, UndefinedMenuNumberShowsInvalidMessageAndContinues) {
    MainMenuControllerFixture fixture;
    fixture.io.enqueueInput("9");
    fixture.io.enqueueInput("0");

    fixture.controller.run();

    EXPECT_NE(fixture.io.allOutput().find("잘못된 입력"), std::string::npos);
}

// AC: 1~6번을 고르면 각각 대응하는 메뉴 이름과 함께 "아직 구현되지 않았습니다"가
// 표시되고(Phase 0은 골격만), 프로그램이 죽지 않고 메인 메뉴로 돌아온다.
TEST(MainMenuControllerTest, EachStubMenuShowsItsOwnNameAsNotImplemented) {
    struct Case {
        std::string input;
        std::string expectedName;
    };
    const Case cases[] = {
        { "1", "시료 관리" },
        { "2", "시료 주문" },
        { "3", "승인" },
        { "4", "모니터링" },
        { "5", "생산 라인" },
        { "6", "출고" },
    };

    for (const auto& c : cases) {
        MainMenuControllerFixture fixture;
        fixture.io.enqueueInput(c.input);
        fixture.io.enqueueInput("0");

        fixture.controller.run();

        EXPECT_NE(fixture.io.allOutput().find(c.expectedName), std::string::npos)
            << "input=" << c.input;
        EXPECT_NE(fixture.io.allOutput().find("아직 구현되지 않았습니다"), std::string::npos)
            << "input=" << c.input;
    }
}

// 회귀 방지: 메인 메뉴 대기 중 표준 입력이 끊겨도(EOF) 정상 종료된다.
TEST(MainMenuControllerTest, StandardInputClosedAtMainMenuStillReturnsFromRun) {
    MainMenuControllerFixture fixture;
    fixture.io.simulateEofWhenEmpty(true);

    fixture.controller.run();

    EXPECT_NE(fixture.io.allOutput().find("종료"), std::string::npos);
}
