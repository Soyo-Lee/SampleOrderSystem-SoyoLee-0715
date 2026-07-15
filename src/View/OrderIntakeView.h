#pragma once

// 1. 표준 라이브러리
#include <string>

// 2. 프로젝트 헤더
#include "IConsoleIO.h"
#include "Model/Order.h"
#include "Model/Sample.h"

namespace View {

// docs/features/order-intake.md "[2] 시료 주문" 메뉴 전용 View. 입력값의
// 해석/검증은 하지 않고(계층 책임: View = 화면 출력 + 원본 입력 반환) IConsoleIO로
// 부터 읽은 원본 문자열을 그대로 반환한다. 검증은 Controller가 담당한다.
class OrderIntakeView {
public:
    explicit OrderIntakeView(IConsoleIO& io);
    ~OrderIntakeView() = default;

    OrderIntakeView(const OrderIntakeView&) = delete;
    OrderIntakeView& operator=(const OrderIntakeView&) = delete;

    // 메뉴 헤더 출력.
    void showHeader();

    // 입력 프롬프트. 원본 문자열을 그대로 반환한다(검증은 Controller 책임).
    std::string promptSampleId();
    std::string promptCustomerName();
    std::string promptQuantity();

    // 존재하지 않는 시료 ID로 접수를 시도했을 때 안내.
    void showSampleNotFound(const std::string& sampleId);

    // 수량이 1 이상의 정수가 아닐 때 안내.
    void showInvalidQuantity();

    // 접수 전 최종 확인 화면(시료명/ID, 고객명, 수량).
    void showConfirmation(const Model::Sample& sample, const std::string& customerName, int quantity);

    // [Y]/[N] 확인 선택 입력. 원본 문자열을 그대로 반환한다.
    std::string promptConfirmChoice();

    // 사용자가 접수를 취소했을 때 안내.
    void showCancelled();

    // 접수 완료 후 주문번호/상태 안내.
    void showIntakeSuccess(const Model::Order& order);

private:
    IConsoleIO& io_;
};

}  // namespace View
