#pragma once

// 2. 프로젝트 헤더
#include "View/MainMenuView.h"

namespace Controller {

// 입력 해석 -> (Phase 0에서는 아직 없는) Model 호출 -> 다음 View 선택을 담당한다.
// Mission1/ConsoleMVC의 MenuController 골격을 이 저장소의 실제 7개 메뉴에 맞게
// 일반화했다. Phase 0에서는 6개 업무 메뉴 모두 "아직 구현되지 않았습니다" 스텁으로만
// 연결하고, 실제 동작은 Phase 2~7에서 각 메뉴별로 채운다.
class MainMenuController {
public:
    explicit MainMenuController(View::MainMenuView& view);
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
};

}  // namespace Controller
