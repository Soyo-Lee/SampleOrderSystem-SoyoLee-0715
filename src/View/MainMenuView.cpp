// 1. 대응 헤더
#include "MainMenuView.h"

namespace View {

MainMenuView::MainMenuView(IConsoleIO& io) : io_(io) {
}

void MainMenuView::showMainMenu() {
    io_.write("반도체 시료 생산주문관리 시스템 (S-Semi)\n");
    io_.write("==================================================\n");
    io_.write("[1] 시료 관리\n");
    io_.write("[2] 시료 주문\n");
    io_.write("[3] 주문 승인/거절\n");
    io_.write("[4] 모니터링\n");
    io_.write("[5] 생산 라인\n");
    io_.write("[6] 출고 처리\n");
    io_.write("[0] 종료\n");
}

std::string MainMenuView::promptMainMenuChoice() {
    io_.write("선택 > ");
    return io_.readLine();
}

void MainMenuView::showInvalidInputMessage() {
    io_.write("잘못된 입력입니다. 다시 입력해주세요.\n");
}

void MainMenuView::showNotImplemented(const std::string& menuName) {
    io_.write("[" + menuName + "] 메뉴는 아직 구현되지 않았습니다.\n");
}

void MainMenuView::showGoodbye() {
    io_.write("프로그램을 종료합니다.\n");
}

}  // namespace View
