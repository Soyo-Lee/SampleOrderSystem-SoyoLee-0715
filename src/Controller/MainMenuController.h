#pragma once

// 1. 표준 라이브러리
#include <functional>
#include <string>

// 2. 프로젝트 헤더
#include "Controller/MonitoringController.h"
#include "Controller/OrderApprovalController.h"
#include "Controller/OrderIntakeController.h"
#include "Controller/ProductionLineController.h"
#include "Controller/SampleManagementController.h"
#include "Controller/ShipmentReleaseController.h"
#include "Repository/OrderRepository.h"
#include "Repository/SampleRepository.h"
#include "View/IConsoleIO.h"
#include "View/MainMenuView.h"
#include "View/MonitoringView.h"
#include "View/OrderApprovalView.h"
#include "View/OrderIntakeView.h"
#include "View/ProductionLineView.h"
#include "View/SampleManagementView.h"
#include "View/ShipmentReleaseView.h"

namespace Controller {

// 메인 메뉴 Composition 계층: 요약 정보 표시 + 6개 업무 메뉴(시료 관리/시료
// 주문/승인·거절/모니터링/생산 라인/출고 처리)를 각자의 View/Controller로
// 배선한다(docs/features/main-menu.md, docs/PLAN.md Phase 8). 각 업무 메뉴의
// View/Controller는 이 클래스가 내부적으로 소유·조립한다 - main.cpp
// Composition Root는 콘솔 I/O/Repository/시각 제공자만 준비해서 넘긴다.
class MainMenuController {
public:
    using NowProvider = std::function<std::string()>;

    // nowProvider: 시료 주문 접수/주문 승인/출고 처리에서 필요한 "현재 시각"을
    // 공급한다(docs/SPEC.md ADR-002 - 시스템 시계를 직접 호출하지 않는다).
    MainMenuController(View::MainMenuView& view, View::IConsoleIO& io, Repository::SampleRepository& sampleRepository,
        Repository::OrderRepository& orderRepository, NowProvider nowProvider);
    ~MainMenuController() = default;

    MainMenuController(const MainMenuController&) = delete;
    MainMenuController& operator=(const MainMenuController&) = delete;

    // 메인 메뉴 표시 -> 입력 -> 처리를 `0`(종료) 입력까지 반복한다.
    void run();

private:
    enum class MenuChoice {
        SAMPLE_MANAGEMENT,
        ORDER_INTAKE,
        APPROVAL_REJECTION,
        MONITORING,
        PRODUCTION_LINE,
        SHIPMENT_RELEASE,
        EXIT,
        INVALID,
    };

    MenuChoice parseMenuChoice(const std::string& rawInput) const;

    View::MainMenuView& view_;
    Repository::SampleRepository& sampleRepository_;
    Repository::OrderRepository& orderRepository_;

    View::SampleManagementView sampleManagementView_;
    SampleManagementController sampleManagementController_;
    View::OrderIntakeView orderIntakeView_;
    OrderIntakeController orderIntakeController_;
    View::OrderApprovalView orderApprovalView_;
    OrderApprovalController orderApprovalController_;
    View::MonitoringView monitoringView_;
    MonitoringController monitoringController_;
    View::ProductionLineView productionLineView_;
    ProductionLineController productionLineController_;
    View::ShipmentReleaseView shipmentReleaseView_;
    ShipmentReleaseController shipmentReleaseController_;
};

}  // namespace Controller
