// docs/features/production-line.md: FIFO 큐 표시(현재 처리 중 1건 + 대기 중 목록),
// 큐가 비어 있으면 "생산 대기 없음"을 안전하게 표시한다.
#include <string>
#include <vector>

#include <gtest/gtest.h>

#include "TestSupport/FakeConsoleIO.h"
#include "View/ProductionLineView.h"

using TestSupport::FakeConsoleIO;
using View::ProductionLineView;
using View::ProductionQueueItemDisplay;

namespace {

struct ProductionLineViewFixture {
    FakeConsoleIO io;
    ProductionLineView view{io};
};

}  // namespace

TEST(ProductionLineViewTest, ShowsCurrentItemWithProgressPercent) {
    ProductionLineViewFixture fixture;
    ProductionQueueItemDisplay current;
    current.orderId = "ORD-0038";
    current.sampleName = "SiC 파워기판-6인치";
    current.quantity = 54;
    current.progressPercent = 72;
    current.expectedCompletionDisplay = "2026-07-15T09:49:00";

    fixture.view.showQueue({current});

    const std::string& output = fixture.io.allOutput();
    EXPECT_NE(output.find("ORD-0038"), std::string::npos);
    EXPECT_NE(output.find("SiC 파워기판-6인치"), std::string::npos);
    EXPECT_NE(output.find("72"), std::string::npos);
    EXPECT_NE(output.find("2026-07-15T09:49:00"), std::string::npos);
}

TEST(ProductionLineViewTest, ShowsWaitingItemsInFifoOrderAfterCurrentItem) {
    ProductionLineViewFixture fixture;
    ProductionQueueItemDisplay current;
    current.orderId = "ORD-0038";
    current.sampleName = "SiC 파워기판-6인치";
    current.progressPercent = 72;

    ProductionQueueItemDisplay waiting1;
    waiting1.orderId = "ORD-0040";
    waiting1.sampleName = "산화막 웨이퍼-SiO2";
    waiting1.progressPercent = -1;

    ProductionQueueItemDisplay waiting2;
    waiting2.orderId = "ORD-0043";
    waiting2.sampleName = "SiC 파워기판-6인치";
    waiting2.progressPercent = -1;

    fixture.view.showQueue({current, waiting1, waiting2});

    const std::string& output = fixture.io.allOutput();
    const auto posCurrent = output.find("ORD-0038");
    const auto posWaiting1 = output.find("ORD-0040");
    const auto posWaiting2 = output.find("ORD-0043");
    ASSERT_NE(posCurrent, std::string::npos);
    ASSERT_NE(posWaiting1, std::string::npos);
    ASSERT_NE(posWaiting2, std::string::npos);
    EXPECT_LT(posCurrent, posWaiting1);
    EXPECT_LT(posWaiting1, posWaiting2);
}

TEST(ProductionLineViewTest, ShowsSafeMessageWhenQueueIsEmpty) {
    ProductionLineViewFixture fixture;

    fixture.view.showEmptyQueue();

    EXPECT_NE(fixture.io.allOutput().find("생산 대기 없음"), std::string::npos);
}
