#pragma once

// 1. 표준 라이브러리
#include <string>

// 2. 프로젝트 헤더
#include "Repository/SampleRepository.h"
#include "View/SampleManagementView.h"

namespace Controller {

// docs/features/sample-management.md Acceptance Criteria 구현: 시료 등록,
// 목록 조회(+재고 표시), 이름 검색. Phase 1에서 완성된 Repository::SampleRepository를
// 그대로 재사용한다(새 저장소를 만들지 않는다). 메인 메뉴 배선(main.cpp,
// MainMenuController)은 Phase 8에서 연결하며, 이 클래스는 독립적으로 생성/실행
// 가능하다.
class SampleManagementController {
public:
    SampleManagementController(View::SampleManagementView& view, Repository::SampleRepository& repository);
    ~SampleManagementController() = default;

    SampleManagementController(const SampleManagementController&) = delete;
    SampleManagementController& operator=(const SampleManagementController&) = delete;

    // 시료 관리 하위 메뉴 표시 -> 입력 -> 처리를 "0"(이전 메뉴) 입력까지 반복한다.
    void run();

private:
    enum class MenuChoice {
        REGISTER,
        LIST,
        SEARCH,
        BACK,
        INVALID,
    };

    MenuChoice parseMenuChoice(const std::string& rawInput) const;

    void handleRegister();
    void handleList();
    void handleSearch();

    View::SampleManagementView& view_;
    Repository::SampleRepository& repository_;
};

}  // namespace Controller
