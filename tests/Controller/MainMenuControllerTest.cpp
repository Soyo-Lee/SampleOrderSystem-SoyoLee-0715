// docs/PLAN.md Phase 8: 메인 메뉴 통합 - 요약 정보 표시 + 6개 업무 메뉴를 실제
// Controller로 배선한다. TDD Red 단계 — 구현 전에 먼저 작성한다.
#include <cstdio>
#include <string>

#include <gtest/gtest.h>

#include "Controller/MainMenuController.h"
#include "Model/Order.h"
#include "Model/OrderStatus.h"
#include "Model/Sample.h"
#include "Repository/OrderRepository.h"
#include "Repository/SampleRepository.h"
#include "TestSupport/FakeConsoleIO.h"
#include "View/MainMenuView.h"

using Controller::MainMenuController;
using Repository::OrderRepository;
using Repository::SampleRepository;
using TestSupport::FakeConsoleIO;
using View::MainMenuView;

namespace {

constexpr const char* kFixedNow = "2026-07-15T09:34:02";

class MainMenuControllerTest : public ::testing::Test {
protected:
    void TearDown() override {
        std::remove(orderPath_.c_str());
        std::remove(samplePath_.c_str());
    }

    std::string orderPath_ = "main_menu_controller_test_orders.json";
    std::string samplePath_ = "main_menu_controller_test_samples.json";
};

}  // namespace

// FakeConsoleIO는 입력 큐가 비면 "0"(종료/뒤로가기)을 반환하므로 run()이 항상
// 종료된다 - 별도로 "0"을 큐에 넣지 않아도 하위 메뉴/메인 메뉴가 순서대로
// 빠져나온다.
TEST_F(MainMenuControllerTest, ExitChoiceReturnsFromRun) {
    SampleRepository sampleRepo(samplePath_);
    OrderRepository orderRepo(orderPath_);
    FakeConsoleIO io;
    MainMenuView view(io);
    MainMenuController controller(view, io, sampleRepo, orderRepo, [] { return std::string(kFixedNow); });
    io.enqueueInput("0");

    controller.run();  // 반환되지 않으면 테스트가 타임아웃/행으로 실패한다.

    SUCCEED();
}

TEST_F(MainMenuControllerTest, NonNumericInputShowsInvalidMessageAndContinues) {
    SampleRepository sampleRepo(samplePath_);
    OrderRepository orderRepo(orderPath_);
    FakeConsoleIO io;
    MainMenuView view(io);
    MainMenuController controller(view, io, sampleRepo, orderRepo, [] { return std::string(kFixedNow); });
    io.enqueueInput("abc");
    io.enqueueInput("0");

    controller.run();

    EXPECT_NE(io.allOutput().find("잘못된 입력"), std::string::npos);
    EXPECT_NE(io.allOutput().find("종료"), std::string::npos);
}

TEST_F(MainMenuControllerTest, UndefinedMenuNumberShowsInvalidMessageAndContinues) {
    SampleRepository sampleRepo(samplePath_);
    OrderRepository orderRepo(orderPath_);
    FakeConsoleIO io;
    MainMenuView view(io);
    MainMenuController controller(view, io, sampleRepo, orderRepo, [] { return std::string(kFixedNow); });
    io.enqueueInput("9");
    io.enqueueInput("0");

    controller.run();

    EXPECT_NE(io.allOutput().find("잘못된 입력"), std::string::npos);
}

// 회귀 방지: 메인 메뉴 대기 중 표준 입력이 끊겨도(EOF) 정상 종료된다.
TEST_F(MainMenuControllerTest, StandardInputClosedAtMainMenuStillReturnsFromRun) {
    SampleRepository sampleRepo(samplePath_);
    OrderRepository orderRepo(orderPath_);
    FakeConsoleIO io;
    MainMenuView view(io);
    MainMenuController controller(view, io, sampleRepo, orderRepo, [] { return std::string(kFixedNow); });
    io.simulateEofWhenEmpty(true);

    controller.run();

    EXPECT_NE(io.allOutput().find("종료"), std::string::npos);
}

// AC: 실행 시 요약 정보(등록 시료 종수/총 재고/전체 주문 건수/생산라인 대기
// 건수)가 실제 데이터와 일치하게 표시된다. 전체 주문 건수는 REJECTED를
// 포함한다(모니터링 집계와 달리 문자 그대로 "전체" 건수 - docs/features/
// main-menu.md 결정 사항 참고).
TEST_F(MainMenuControllerTest, ShowsSummaryInfoMatchingRepositoryData) {
    {
        SampleRepository sampleRepo(samplePath_);
        Model::Sample s1;
        s1.id = "SMP-1";
        s1.name = "실리콘 웨이퍼-8인치";
        s1.avgProductionTimeMin = 10.0;
        s1.yield = 0.9;
        s1.stockQty = 150;
        sampleRepo.create(s1);
        Model::Sample s2;
        s2.id = "SMP-2";
        s2.name = "포토레지스트-PR7";
        s2.avgProductionTimeMin = 5.0;
        s2.yield = 0.95;
        s2.stockQty = 100;
        sampleRepo.create(s2);

        OrderRepository orderRepo(orderPath_);
        Model::Order reserved;
        reserved.orderId = "ORD-1";
        reserved.sampleId = "SMP-1";
        reserved.customerName = "고객A";
        reserved.quantity = 5;
        reserved.status = Model::OrderStatus::RESERVED;
        reserved.createdAt = "2026-07-14T09:00:00";
        orderRepo.create(reserved);

        Model::Order producing1;
        producing1.orderId = "ORD-2";
        producing1.sampleId = "SMP-1";
        producing1.customerName = "고객B";
        producing1.quantity = 10;
        producing1.status = Model::OrderStatus::PRODUCING;
        producing1.createdAt = "2026-07-14T09:00:00";
        orderRepo.create(producing1);

        Model::Order producing2;
        producing2.orderId = "ORD-3";
        producing2.sampleId = "SMP-2";
        producing2.customerName = "고객C";
        producing2.quantity = 20;
        producing2.status = Model::OrderStatus::PRODUCING;
        producing2.createdAt = "2026-07-14T09:00:00";
        orderRepo.create(producing2);

        Model::Order rejected;
        rejected.orderId = "ORD-4";
        rejected.sampleId = "SMP-2";
        rejected.customerName = "고객D";
        rejected.quantity = 3;
        rejected.status = Model::OrderStatus::REJECTED;
        rejected.createdAt = "2026-07-14T09:00:00";
        orderRepo.create(rejected);
    }

    SampleRepository sampleRepo(samplePath_);
    OrderRepository orderRepo(orderPath_);
    FakeConsoleIO io;
    MainMenuView view(io);
    MainMenuController controller(view, io, sampleRepo, orderRepo, [] { return std::string(kFixedNow); });
    io.enqueueInput("0");

    controller.run();

    const std::string& output = io.allOutput();
    EXPECT_NE(output.find("2종"), std::string::npos);        // 등록 시료 2종
    EXPECT_NE(output.find("250 ea"), std::string::npos);      // 총 재고 150+100
    EXPECT_NE(output.find("4건"), std::string::npos);         // 전체 주문 4건(REJECTED 포함)
    EXPECT_NE(output.find("2건 대기"), std::string::npos);    // 생산라인 대기(PRODUCING) 2건
}

// AC: 각 메뉴 번호를 선택하면 해당 하위 메뉴로 이동한다. 각 하위 메뉴가 실제로
// 실행됐다는 것을, 데이터가 없을 때만 나오는 하위 메뉴 고유 문구로 확인한다
// (메인 메뉴 자체의 항목 이름과 겹치지 않는 문구를 사용한다).
TEST_F(MainMenuControllerTest, MenuChoiceOneEntersSampleManagement) {
    SampleRepository sampleRepo(samplePath_);
    OrderRepository orderRepo(orderPath_);
    FakeConsoleIO io;
    MainMenuView view(io);
    MainMenuController controller(view, io, sampleRepo, orderRepo, [] { return std::string(kFixedNow); });
    io.enqueueInput("1");

    controller.run();

    EXPECT_NE(io.allOutput().find("시료 목록 조회"), std::string::npos);
}

TEST_F(MainMenuControllerTest, MenuChoiceTwoEntersOrderIntake) {
    SampleRepository sampleRepo(samplePath_);
    OrderRepository orderRepo(orderPath_);
    FakeConsoleIO io;
    MainMenuView view(io);
    MainMenuController controller(view, io, sampleRepo, orderRepo, [] { return std::string(kFixedNow); });
    io.enqueueInput("2");

    controller.run();

    EXPECT_NE(io.allOutput().find("존재하지 않는 시료 ID"), std::string::npos);
}

TEST_F(MainMenuControllerTest, MenuChoiceThreeEntersApprovalRejection) {
    SampleRepository sampleRepo(samplePath_);
    OrderRepository orderRepo(orderPath_);
    FakeConsoleIO io;
    MainMenuView view(io);
    MainMenuController controller(view, io, sampleRepo, orderRepo, [] { return std::string(kFixedNow); });
    io.enqueueInput("3");

    controller.run();

    EXPECT_NE(io.allOutput().find("예약 주문이 없습니다"), std::string::npos);
}

TEST_F(MainMenuControllerTest, MenuChoiceFourEntersMonitoring) {
    SampleRepository sampleRepo(samplePath_);
    OrderRepository orderRepo(orderPath_);
    FakeConsoleIO io;
    MainMenuView view(io);
    MainMenuController controller(view, io, sampleRepo, orderRepo, [] { return std::string(kFixedNow); });
    io.enqueueInput("4");

    controller.run();

    EXPECT_NE(io.allOutput().find("상태별 주문 현황"), std::string::npos);
}

TEST_F(MainMenuControllerTest, MenuChoiceFiveEntersProductionLine) {
    SampleRepository sampleRepo(samplePath_);
    OrderRepository orderRepo(orderPath_);
    FakeConsoleIO io;
    MainMenuView view(io);
    MainMenuController controller(view, io, sampleRepo, orderRepo, [] { return std::string(kFixedNow); });
    io.enqueueInput("5");

    controller.run();

    EXPECT_NE(io.allOutput().find("생산 대기 없음"), std::string::npos);
}

TEST_F(MainMenuControllerTest, MenuChoiceSixEntersShipmentRelease) {
    SampleRepository sampleRepo(samplePath_);
    OrderRepository orderRepo(orderPath_);
    FakeConsoleIO io;
    MainMenuView view(io);
    MainMenuController controller(view, io, sampleRepo, orderRepo, [] { return std::string(kFixedNow); });
    io.enqueueInput("6");

    controller.run();

    EXPECT_NE(io.allOutput().find("출고 가능 주문 없음"), std::string::npos);
}
