// 2. 프로젝트 헤더
#include "Controller/MainMenuController.h"
#include "View/ConsoleEncoding.h"
#include "View/ConsoleIO.h"
#include "View/MainMenuView.h"

int main() {
    // 콘솔 입출력 코드페이지를 UTF-8로 강제해 한글 출력 깨짐을 방지한다
    // (docs/SPEC.md ADR-006).
    View::configureConsoleForUtf8();

    // Composition Root: View/Controller를 조립한다. Phase 0에서는 Model/Repository를
    // 아직 배선하지 않는다 — 실제 업무 메뉴 연결은 Phase 2~7에서 이뤄진다.
    View::ConsoleIO consoleIo;
    View::MainMenuView view(consoleIo);
    Controller::MainMenuController controller(view);

    controller.run();

    return 0;
}
