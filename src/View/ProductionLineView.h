#pragma once

// 1. 표준 라이브러리
#include <string>
#include <vector>

// 2. 프로젝트 헤더
#include "IConsoleIO.h"

namespace View {

// 생산 라인 화면에 표시할 한 항목. items[0]은 "현재 처리 중"(progressPercent가
// 유효한 0~100 값)이고, 나머지는 "대기 중"(FIFO 순, progressPercent는 표시하지
// 않으므로 -1)이다(docs/features/production-line.md 표시 예시 참고, 레이아웃 자유).
struct ProductionQueueItemDisplay {
    std::string orderId;
    std::string sampleName;
    int quantity = 0;  // 실 생산량(actualProductionQty)
    int progressPercent = -1;
    std::string expectedCompletionDisplay;  // 이미 사람이 읽을 문자열로 포맷된 값
};

// Phase 5: PRODUCING 큐(현재 처리 중 1건 + 대기 중 목록)를 콘솔에 표시한다.
class ProductionLineView {
public:
    explicit ProductionLineView(IConsoleIO& io);
    ~ProductionLineView() = default;

    ProductionLineView(const ProductionLineView&) = delete;
    ProductionLineView& operator=(const ProductionLineView&) = delete;

    // items가 비어 있지 않다고 가정한다(비어 있으면 showEmptyQueue()를 호출할 것).
    void showQueue(const std::vector<ProductionQueueItemDisplay>& items);

    // 생산 큐가 비어 있을 때 예외 없이 "생산 대기 없음"을 안전하게 표시한다.
    void showEmptyQueue();

private:
    IConsoleIO& io_;
};

}  // namespace View
