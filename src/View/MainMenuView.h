#pragma once

// 1. 표준 라이브러리
#include <string>

// 2. 프로젝트 헤더
#include "IConsoleIO.h"

namespace View {

// Mission1/ConsoleMVC가 검증한 "메뉴 표시 -> 입력 처리" 골격을 이 저장소의
// 실제 7개 메뉴(시료 관리/시료 주문/승인·거절/모니터링/생산 라인/출고/메인)에
// 맞게 일반화한 View. Phase 0에서는 얇은 뼈대만 세우고, 각 업무 메뉴의 실제
// 화면(등록 폼, 목록 등)은 Phase 2~7에서 추가한다. 입력값의 해석/검증은 하지
// 않고 IConsoleIO로부터 읽은 원본 문자열을 그대로 반환한다.
class MainMenuView {
public:
    explicit MainMenuView(IConsoleIO& io);
    ~MainMenuView() = default;

    MainMenuView(const MainMenuView&) = delete;
    MainMenuView& operator=(const MainMenuView&) = delete;

    // 메인 메뉴(7개 항목: 업무 메뉴 6개 + 종료)를 출력하고 선택 입력을
    // 원본 문자열로 반환한다.
    void showMainMenu();
    std::string promptMainMenuChoice();

    // 잘못된 입력(숫자가 아니거나 정의되지 않은 번호) 안내를 출력한다.
    void showInvalidInputMessage();

    // Phase 0 골격 단계: 선택한 업무 메뉴가 아직 구현되지 않았음을 안내한다.
    // menuName은 화면에 그대로 노출된다(예: "시료 관리").
    void showNotImplemented(const std::string& menuName);

    // 종료 인사.
    void showGoodbye();

private:
    IConsoleIO& io_;
};

}  // namespace View
