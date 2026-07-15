// docs/features/order-intake.md 표시 예시(레이아웃 자유) 기반. TDD Red 단계 —
// OrderIntakeView.h/.cpp가 구현되기 전에 먼저 작성한다.
#include <gtest/gtest.h>

#include "Model/Order.h"
#include "Model/Sample.h"
#include "TestSupport/FakeConsoleIO.h"
#include "View/OrderIntakeView.h"

using TestSupport::FakeConsoleIO;
using View::OrderIntakeView;

TEST(OrderIntakeViewTest, ShowHeaderMentionsOrderIntakeMenuName) {
    FakeConsoleIO io;
    OrderIntakeView view(io);

    view.showHeader();

    EXPECT_NE(io.allOutput().find("시료 주문"), std::string::npos);
}

TEST(OrderIntakeViewTest, PromptSampleIdReturnsRawInput) {
    FakeConsoleIO io;
    io.enqueueInput("S-003");
    OrderIntakeView view(io);

    const std::string sampleId = view.promptSampleId();

    EXPECT_EQ(sampleId, "S-003");
}

TEST(OrderIntakeViewTest, PromptCustomerNameReturnsRawInput) {
    FakeConsoleIO io;
    io.enqueueInput("삼성전자 파운드리");
    OrderIntakeView view(io);

    const std::string customerName = view.promptCustomerName();

    EXPECT_EQ(customerName, "삼성전자 파운드리");
}

TEST(OrderIntakeViewTest, PromptQuantityReturnsRawInput) {
    FakeConsoleIO io;
    io.enqueueInput("200");
    OrderIntakeView view(io);

    const std::string quantity = view.promptQuantity();

    EXPECT_EQ(quantity, "200");
}

TEST(OrderIntakeViewTest, ShowSampleNotFoundMentionsSampleId) {
    FakeConsoleIO io;
    OrderIntakeView view(io);

    view.showSampleNotFound("S-999");

    EXPECT_NE(io.allOutput().find("S-999"), std::string::npos);
}

TEST(OrderIntakeViewTest, ShowInvalidQuantityMentionsQuantityRule) {
    FakeConsoleIO io;
    OrderIntakeView view(io);

    view.showInvalidQuantity();

    EXPECT_NE(io.allOutput().find("1 이상"), std::string::npos);
}

TEST(OrderIntakeViewTest, ShowConfirmationIncludesSampleCustomerAndQuantity) {
    FakeConsoleIO io;
    OrderIntakeView view(io);
    Model::Sample sample;
    sample.id = "S-003";
    sample.name = "SiC 파워기판-6인치";

    view.showConfirmation(sample, "삼성전자 파운드리", 200);

    const std::string& output = io.allOutput();
    EXPECT_NE(output.find("SiC 파워기판-6인치"), std::string::npos);
    EXPECT_NE(output.find("S-003"), std::string::npos);
    EXPECT_NE(output.find("삼성전자 파운드리"), std::string::npos);
    EXPECT_NE(output.find("200"), std::string::npos);
}

TEST(OrderIntakeViewTest, PromptConfirmChoiceReturnsRawInput) {
    FakeConsoleIO io;
    io.enqueueInput("Y");
    OrderIntakeView view(io);

    const std::string choice = view.promptConfirmChoice();

    EXPECT_EQ(choice, "Y");
}

TEST(OrderIntakeViewTest, ShowCancelledMentionsCancellation) {
    FakeConsoleIO io;
    OrderIntakeView view(io);

    view.showCancelled();

    EXPECT_NE(io.allOutput().find("취소"), std::string::npos);
}

TEST(OrderIntakeViewTest, ShowIntakeSuccessIncludesOrderIdAndStatus) {
    FakeConsoleIO io;
    OrderIntakeView view(io);
    Model::Order order;
    order.orderId = "ORD-20260416-0043";
    order.status = "RESERVED";

    view.showIntakeSuccess(order);

    const std::string& output = io.allOutput();
    EXPECT_NE(output.find("ORD-20260416-0043"), std::string::npos);
    EXPECT_NE(output.find("RESERVED"), std::string::npos);
}
