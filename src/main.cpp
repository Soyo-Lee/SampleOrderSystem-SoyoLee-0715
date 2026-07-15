// 1. 표준 라이브러리
#include <chrono>

// 2. 프로젝트 헤더
#include "Controller/MainMenuController.h"
#include "Domain/TimeUtil.h"
#include "Repository/OrderRepository.h"
#include "Repository/SampleRepository.h"
#include "View/ConsoleEncoding.h"
#include "View/ConsoleIO.h"
#include "View/MainMenuView.h"

int main() {
    // 콘솔 입출력 코드페이지를 UTF-8로 강제해 한글 출력 깨짐을 방지한다
    // (docs/SPEC.md ADR-006).
    View::configureConsoleForUtf8();

    // Composition Root: Repository/View/Controller를 조립한다(docs/PLAN.md
    // Phase 8). 데이터 파일 위치는 실행 파일 기준 상대 경로(CLAUDE.md 5절).
    Repository::SampleRepository sampleRepository("data/samples.json");
    Repository::OrderRepository orderRepository("data/orders.json");

    View::ConsoleIO consoleIo;
    View::MainMenuView view(consoleIo);
    Controller::MainMenuController controller(
        view, consoleIo, sampleRepository, orderRepository, [] { return Domain::toIso8601(std::chrono::system_clock::now()); });

    controller.run();

    return 0;
}
