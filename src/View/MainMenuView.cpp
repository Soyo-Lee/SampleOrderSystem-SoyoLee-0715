// 1. 대응 헤더
#include "MainMenuView.h"

// 2. 표준 라이브러리
#include <sstream>

namespace View {

MainMenuView::MainMenuView(IConsoleIO& io) : io_(io) {
}

void MainMenuView::showMainMenu(int sampleCount, int totalStockQty, int totalOrderCount, int producingCount) {
    std::ostringstream summary;
    summary << "반도체 시료 생산주문관리 시스템 (S-Semi)\n"
            << "==================================================\n"
            << "등록 시료  " << sampleCount << "종     총 재고    " << totalStockQty << " ea\n"
            << "전체 주문  " << totalOrderCount << "건     생산라인   " << producingCount << "건 대기\n"
            << "--------------------------------------------------\n";
    io_.write(summary.str());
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

void MainMenuView::showGoodbye() {
    io_.write("프로그램을 종료합니다.\n");
}

}  // namespace View
