// docs/features/sample-management.md Acceptance Criteria 구현: 시료 등록,
// 목록 조회(+재고 표시), 이름 검색. TDD Red 단계 — SampleManagementController가
// 실제 로직을 구현하기 전에 먼저 작성한다. Repository::SampleRepository는 Phase 1에서
// 완성된 것을 그대로 재사용한다(새로 만들지 않는다).
#include <cstdio>
#include <string>

#include <gtest/gtest.h>

#include "Controller/SampleManagementController.h"
#include "Repository/SampleRepository.h"
#include "TestSupport/FakeConsoleIO.h"
#include "View/SampleManagementView.h"

using Controller::SampleManagementController;
using Repository::SampleRepository;
using TestSupport::FakeConsoleIO;
using View::SampleManagementView;

namespace {

class SampleManagementControllerTest : public ::testing::Test {
protected:
    void TearDown() override {
        std::remove(path_.c_str());
    }

    std::string path_ = "sample_management_controller_test.json";
};

}  // namespace

// AC: 시료 등록 시 ID/이름/평균 생산시간/수율이 정확히 저장된다.
TEST_F(SampleManagementControllerTest, RegisterSavesIdNameAvgTimeAndYield) {
    SampleRepository repository(path_);
    FakeConsoleIO io;
    SampleManagementView view(io);
    SampleManagementController controller(view, repository);

    io.enqueueInput("1");             // 등록
    io.enqueueInput("S-001");         // id
    io.enqueueInput("실리콘 웨이퍼");   // name
    io.enqueueInput("0.5");           // avgProductionTimeMin
    io.enqueueInput("0.92");          // yield
    io.enqueueInput("100");           // stockQty
    io.enqueueInput("0");             // 이전 메뉴로

    controller.run();

    const auto found = repository.findById("S-001");
    ASSERT_TRUE(found.has_value());
    EXPECT_EQ(found->name, "실리콘 웨이퍼");
    EXPECT_DOUBLE_EQ(found->avgProductionTimeMin, 0.5);
    EXPECT_DOUBLE_EQ(found->yield, 0.92);
    EXPECT_EQ(found->stockQty, 100);
}

// 초기 재고 수량 입력을 비워두면 0으로 시작한다(features 문서에서 확정한 결정).
TEST_F(SampleManagementControllerTest, RegisterWithBlankStockQtyDefaultsToZero) {
    SampleRepository repository(path_);
    FakeConsoleIO io;
    SampleManagementView view(io);
    SampleManagementController controller(view, repository);

    io.enqueueInput("1");
    io.enqueueInput("S-002");
    io.enqueueInput("이름");
    io.enqueueInput("1.0");
    io.enqueueInput("0.8");
    io.enqueueInput("");  // 재고 수량 미입력
    io.enqueueInput("0");

    controller.run();

    const auto found = repository.findById("S-002");
    ASSERT_TRUE(found.has_value());
    EXPECT_EQ(found->stockQty, 0);
}

// AC: 중복된 시료 ID로 등록을 시도하면 거부된다.
TEST_F(SampleManagementControllerTest, RegisterRejectsDuplicateId) {
    SampleRepository repository(path_);
    Model::Sample existing;
    existing.id = "S-100";
    existing.name = "기존 시료";
    repository.create(existing);

    FakeConsoleIO io;
    SampleManagementView view(io);
    SampleManagementController controller(view, repository);

    io.enqueueInput("1");
    io.enqueueInput("S-100");     // 중복 id
    io.enqueueInput("0");

    controller.run();

    EXPECT_NE(io.allOutput().find("중복"), std::string::npos);
    const auto all = repository.findAll();
    EXPECT_EQ(all.size(), 1u);
    EXPECT_EQ(all[0].name, "기존 시료");
}

// AC: 시료 목록 조회 시 현재 재고 수량이 함께 표시된다.
TEST_F(SampleManagementControllerTest, ListShowsSamplesWithCurrentStockQty) {
    SampleRepository repository(path_);
    Model::Sample sample;
    sample.id = "S-200";
    sample.name = "목록 확인용";
    sample.stockQty = 30;
    repository.create(sample);

    FakeConsoleIO io;
    SampleManagementView view(io);
    SampleManagementController controller(view, repository);

    io.enqueueInput("2");  // 목록 조회
    io.enqueueInput("0");

    controller.run();

    const std::string& output = io.allOutput();
    EXPECT_NE(output.find("S-200"), std::string::npos);
    EXPECT_NE(output.find("목록 확인용"), std::string::npos);
    EXPECT_NE(output.find("30"), std::string::npos);
}

// AC: 시료가 하나도 없어도 예외 없이 "등록된 시료 없음"을 안내한다.
TEST_F(SampleManagementControllerTest, ListShowsNoSamplesRegisteredMessageWhenEmpty) {
    SampleRepository repository(path_);
    FakeConsoleIO io;
    SampleManagementView view(io);
    SampleManagementController controller(view, repository);

    io.enqueueInput("2");
    io.enqueueInput("0");

    EXPECT_NO_THROW(controller.run());
    EXPECT_NE(io.allOutput().find("등록된 시료 없음"), std::string::npos);
}

// AC: 이름으로 검색 시 일치하는 시료만 반환된다.
TEST_F(SampleManagementControllerTest, SearchByNameReturnsOnlyMatchingSamples) {
    SampleRepository repository(path_);
    Model::Sample a;
    a.id = "S-300";
    a.name = "실리콘 웨이퍼-8인치";
    repository.create(a);
    Model::Sample b;
    b.id = "S-301";
    b.name = "실리콘 카바이드 기판";
    repository.create(b);
    Model::Sample c;
    c.id = "S-302";
    c.name = "GaN 에피택셜-4인치";
    repository.create(c);

    FakeConsoleIO io;
    SampleManagementView view(io);
    SampleManagementController controller(view, repository);

    io.enqueueInput("3");     // 검색
    io.enqueueInput("실리콘");  // 키워드
    io.enqueueInput("0");

    controller.run();

    const std::string& output = io.allOutput();
    EXPECT_NE(output.find("실리콘 웨이퍼-8인치"), std::string::npos);
    EXPECT_NE(output.find("실리콘 카바이드 기판"), std::string::npos);
    EXPECT_EQ(output.find("GaN 에피택셜-4인치"), std::string::npos);
}

TEST_F(SampleManagementControllerTest, ExitChoiceReturnsFromRun) {
    SampleRepository repository(path_);
    FakeConsoleIO io;
    SampleManagementView view(io);
    SampleManagementController controller(view, repository);

    io.enqueueInput("0");

    controller.run();  // 반환되지 않으면 테스트가 타임아웃/행으로 실패한다.

    SUCCEED();
}

TEST_F(SampleManagementControllerTest, InvalidMenuNumberShowsInvalidMessageAndContinues) {
    SampleRepository repository(path_);
    FakeConsoleIO io;
    SampleManagementView view(io);
    SampleManagementController controller(view, repository);

    io.enqueueInput("9");
    io.enqueueInput("0");

    controller.run();

    EXPECT_NE(io.allOutput().find("잘못된 입력"), std::string::npos);
}

// 회귀 방지: 하위 메뉴 대기 중 표준 입력이 끊겨도(EOF) 정상 종료된다.
TEST_F(SampleManagementControllerTest, StandardInputClosedStillReturnsFromRun) {
    SampleRepository repository(path_);
    FakeConsoleIO io;
    SampleManagementView view(io);
    SampleManagementController controller(view, repository);

    io.simulateEofWhenEmpty(true);

    EXPECT_NO_THROW(controller.run());
}
