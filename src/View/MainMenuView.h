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

    // 메인 메뉴(7개 항목: 업무 메뉴 6개 + 종료)와 요약 정보(등록 시료 종수/
    // 총 재고/전체 주문 건수 - REJECTED 포함/생산라인 대기 건수)를 출력하고
    // 선택 입력을 원본 문자열로 반환한다(docs/features/main-menu.md).
    void showMainMenu(int sampleCount, int totalStockQty, int totalOrderCount, int producingCount);
    std::string promptMainMenuChoice();

    // 잘못된 입력(숫자가 아니거나 정의되지 않은 번호) 안내를 출력한다.
    void showInvalidInputMessage();

    // 종료 인사.
    void showGoodbye();

private:
    IConsoleIO& io_;
};

}  // namespace View
