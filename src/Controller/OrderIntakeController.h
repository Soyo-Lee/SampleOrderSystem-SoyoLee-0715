#pragma once

// 1. 표준 라이브러리
#include <functional>
#include <string>

// 2. 프로젝트 헤더
#include "Repository/OrderRepository.h"
#include "Repository/SampleRepository.h"
#include "View/OrderIntakeView.h"

namespace Controller {

// docs/features/order-intake.md 구현. 입력 해석 -> 시료 ID 검증(SampleRepository)
// -> 수량 검증 -> 확인 절차 -> RESERVED 상태 Order 생성(OrderRepository)을 담당한다.
// 접수 시각/주문번호 채번은 현재 시각에 의존하므로(외부 의존성), 시각 조회를
// nowProvider로 주입받아 테스트에서 고정된 값으로 결정적으로 검증할 수 있게 한다
// (docs/SPEC.md ADR-002, CLAUDE.md 2절).
class OrderIntakeController {
public:
    using NowProvider = std::function<std::string()>;

    OrderIntakeController(View::OrderIntakeView& view,
                           Repository::SampleRepository& sampleRepository,
                           Repository::OrderRepository& orderRepository,
                           NowProvider nowProvider);
    ~OrderIntakeController() = default;

    OrderIntakeController(const OrderIntakeController&) = delete;
    OrderIntakeController& operator=(const OrderIntakeController&) = delete;

    // 시료 ID -> 고객명 -> 수량을 입력받아 검증 후 확인을 거쳐 접수를 완료(또는
    // 취소/거부)한다. 접수 단계에서는 시료 재고를 변경하지 않는다.
    void run();

private:
    // nowIso8601의 날짜 부분(YYYYMMDD)을 이용해 "ORD-YYYYMMDD-NNNN" 형식의
    // 유일한 주문번호를 채번한다. 같은 날짜의 기존 주문 중 가장 큰 일련번호 다음
    // 값을 사용한다.
    std::string generateOrderId(const std::string& nowIso8601) const;

    View::OrderIntakeView& view_;
    Repository::SampleRepository& sampleRepository_;
    Repository::OrderRepository& orderRepository_;
    NowProvider nowProvider_;
};

}  // namespace Controller
