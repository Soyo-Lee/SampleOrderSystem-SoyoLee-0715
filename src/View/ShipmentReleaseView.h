#pragma once

// 1. 표준 라이브러리
#include <string>
#include <vector>

// 2. 프로젝트 헤더
#include "IConsoleIO.h"
#include "Model/Order.h"
#include "Model/Sample.h"

namespace View {

// docs/features/shipment-release.md 출고 처리 메뉴 전용 View. 목록/결과를
// 화면에 표시하고 사용자의 원본 입력 문자열을 그대로 반환한다(입력 해석은
// Controller 책임 - OrderApprovalView와 동일한 계층 분리 원칙).
class ShipmentReleaseView {
public:
    explicit ShipmentReleaseView(IConsoleIO& io);
    ~ShipmentReleaseView() = default;

    ShipmentReleaseView(const ShipmentReleaseView&) = delete;
    ShipmentReleaseView& operator=(const ShipmentReleaseView&) = delete;

    // CONFIRMED 주문 목록을 번호를 매겨 표시한다. orders와 samples는 순서가
    // 대응하지 않아도 되며, sampleId로 매칭되는 시료명을 함께 보여준다.
    void showConfirmedOrders(const std::vector<Model::Order>& orders, const std::vector<Model::Sample>& samples);

    // 출고 가능한 CONFIRMED 주문이 하나도 없을 때 안내한다.
    void showNoConfirmedOrders();

    // 출고할 주문 번호(목록의 인덱스) 선택을 원본 문자열로 반환한다.
    std::string promptOrderSelection();

    // 잘못된 번호 선택(숫자가 아니거나 목록에 없는 번호) 안내를 출력한다.
    void showInvalidSelection();

    // 출고 처리 완료 결과(주문번호/출고수량/처리일시/CONFIRMED -> RELEASED
    // 상태 전이)를 표시한다.
    void showReleaseResult(const std::string& orderId, int quantity, const std::string& releasedAt);

private:
    IConsoleIO& io_;
};

}  // namespace View
