#pragma once

// 1. 표준 라이브러리
#include <string>
#include <vector>

// 2. 프로젝트 헤더
#include "IConsoleIO.h"
#include "Model/Sample.h"

namespace View {

// docs/features/sample-management.md Acceptance Criteria 대응 View. 시료 등록/
// 목록 조회(+재고 표시)/이름 검색 하위 메뉴의 화면 출력과 원본 입력 문자열 반환만
// 담당한다(입력값 해석/검증은 Controller 책임 — CLAUDE.md 2절 계층 분리).
class SampleManagementView {
public:
    explicit SampleManagementView(IConsoleIO& io);
    ~SampleManagementView() = default;

    SampleManagementView(const SampleManagementView&) = delete;
    SampleManagementView& operator=(const SampleManagementView&) = delete;

    // 시료 관리 하위 메뉴(등록/목록 조회/검색/이전 메뉴)를 출력하고 선택 입력을
    // 원본 문자열로 반환한다.
    void showMenu();
    std::string promptMenuChoice();

    // 시료 등록에 필요한 입력을 순서대로 받는다. 초기 재고 수량은 빈 문자열을
    // 반환할 수 있으며, 그 경우 Controller가 0으로 취급한다.
    std::string promptSampleId();
    std::string promptSampleName();
    std::string promptAvgProductionTimeMin();
    std::string promptYield();
    std::string promptInitialStockQty();

    void showRegisterSuccess(const Model::Sample& sample);
    void showDuplicateIdError(const std::string& id);
    void showInvalidNumberError(const std::string& fieldLabel);
    void showInvalidYieldError();

    // 등록된 시료가 하나도 없으면 "등록된 시료 없음"을 안내하고, 그렇지 않으면
    // ID/이름/평균 생산시간/수율/현재 재고를 표 형태로 출력한다.
    void showSampleList(const std::vector<Model::Sample>& samples);

    std::string promptSearchKeyword();
    // 검색 결과가 비어 있어도 예외 없이 안내 문구를 출력한다.
    void showSearchResults(const std::vector<Model::Sample>& samples);

    void showInvalidInputMessage();

private:
    IConsoleIO& io_;
};

}  // namespace View
