#pragma once

// 1. 표준 라이브러리
#include <string>
#include <vector>

// 2. 프로젝트 헤더
#include "IConsoleIO.h"
#include "Model/Order.h"
#include "Model/Sample.h"

namespace View {

// 재고 부족 안내 화면 표시용 값 객체(docs/PLAN.md Phase 9 — 긴 매개변수
// 목록을 값 객체로 묶어 인수 순서 착각 위험을 줄인다).
struct InsufficientStockDisplay {
    std::string sampleName;
    int stockQty = 0;
    int quantity = 0;
    int shortageQty = 0;
    int actualProductionQty = 0;
    double totalProductionTimeMin = 0.0;
};

// docs/features/order-approval-rejection.md 승인/거절 메뉴 전용 View. 목록/판정
// 결과를 화면에 표시하고 사용자의 원본 입력 문자열을 그대로 반환한다(입력 해석은
// Controller 책임 - MainMenuView와 동일한 계층 분리 원칙).
class OrderApprovalView {
public:
    explicit OrderApprovalView(IConsoleIO& io);
    ~OrderApprovalView() = default;

    OrderApprovalView(const OrderApprovalView&) = delete;
    OrderApprovalView& operator=(const OrderApprovalView&) = delete;

    // RESERVED 주문 목록을 번호를 매겨 표시한다. orders와 samples는 순서가
    // 대응하지 않아도 되며, sampleId로 매칭되는 시료명을 함께 보여준다.
    void showReservedOrders(const std::vector<Model::Order>& orders, const std::vector<Model::Sample>& samples);

    // 승인 대기 중인 RESERVED 주문이 하나도 없을 때 안내한다.
    void showNoReservedOrders();

    // 처리할 주문 번호(목록의 인덱스) 선택을 원본 문자열로 반환한다.
    std::string promptOrderSelection();

    // 잘못된 번호 선택(숫자가 아니거나 목록에 없는 번호) 안내를 출력한다.
    void showInvalidSelection();

    // 재고 충분 시 현재 재고/주문 수량을 안내한다.
    void showSufficientStock(const std::string& sampleName, int stockQty, int quantity);

    // 재고 부족 시 현재 재고/주문 수량/부족분과 실 생산량/총 생산 시간(분)을
    // 안내한다(docs/features/order-approval-rejection.md 표시 예시 참고).
    void showInsufficientStock(const InsufficientStockDisplay& display);

    // [Y] 승인 / [N] 거절 선택을 원본 문자열로 반환한다.
    std::string promptApproveOrReject();

    // Y/N이 아닌 입력을 받았을 때 재입력을 안내한다.
    void showInvalidDecision();

    // 재고 충분 승인 결과(RESERVED -> CONFIRMED)를 표시한다.
    void showConfirmedResult(const std::string& orderId);

    // 재고 부족 승인 결과(RESERVED -> PRODUCING)를 실 생산량과 함께 표시한다.
    void showProducingResult(const std::string& orderId, int actualProductionQty);

    // 거절 결과(RESERVED -> REJECTED)를 표시한다.
    void showRejectedResult(const std::string& orderId);

private:
    IConsoleIO& io_;
};

}  // namespace View
