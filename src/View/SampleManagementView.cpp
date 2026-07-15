// 1. 대응 헤더
#include "SampleManagementView.h"

// 2. 표준 라이브러리
#include <iomanip>
#include <sstream>

namespace View {

SampleManagementView::SampleManagementView(IConsoleIO& io) : io_(io) {
}

void SampleManagementView::showMenu() {
    io_.write("시료 관리\n");
    io_.write("==================================================\n");
    io_.write("[1] 시료 등록\n");
    io_.write("[2] 시료 목록 조회\n");
    io_.write("[3] 시료 검색\n");
    io_.write("[0] 이전 메뉴로\n");
}

std::string SampleManagementView::promptMenuChoice() {
    io_.write("선택 > ");
    return io_.readLine();
}

std::string SampleManagementView::promptSampleId() {
    io_.write("시료 ID > ");
    return io_.readLine();
}

std::string SampleManagementView::promptSampleName() {
    io_.write("이름 > ");
    return io_.readLine();
}

std::string SampleManagementView::promptAvgProductionTimeMin() {
    io_.write("평균 생산시간(분/ea) > ");
    return io_.readLine();
}

std::string SampleManagementView::promptYield() {
    io_.write("수율(0.0~1.0) > ");
    return io_.readLine();
}

std::string SampleManagementView::promptInitialStockQty() {
    io_.write("초기 재고 수량(미입력 시 0) > ");
    return io_.readLine();
}

void SampleManagementView::showRegisterSuccess(const Model::Sample& sample) {
    io_.write("시료 [" + sample.id + "] " + sample.name + " 등록 완료\n");
}

void SampleManagementView::showDuplicateIdError(const std::string& id) {
    io_.write("이미 등록된 시료 ID입니다(중복): " + id + "\n");
}

void SampleManagementView::showInvalidNumberError(const std::string& fieldLabel) {
    io_.write(fieldLabel + " 값이 올바르지 않습니다. 숫자를 입력해주세요.\n");
}

void SampleManagementView::showInvalidYieldError() {
    io_.write("수율은 0.0~1.0 사이의 숫자여야 합니다.\n");
}

void SampleManagementView::showSampleList(const std::vector<Model::Sample>& samples) {
    if (samples.empty()) {
        io_.write("등록된 시료 없음\n");
        return;
    }

    std::ostringstream oss;
    oss << "등록 시료 목록  (총 " << samples.size() << "종)\n";
    oss << std::left << std::setw(8) << "ID" << std::setw(20) << "시료명" << std::setw(16) << "평균 생산시간"
        << std::setw(8) << "수율" << "현재 재고" << "\n";

    for (const auto& sample : samples) {
        oss << std::left << std::setw(8) << sample.id << std::setw(20) << sample.name << std::setw(16)
            << sample.avgProductionTimeMin << std::setw(8) << sample.yield << sample.stockQty << " ea\n";
    }

    io_.write(oss.str());
}

std::string SampleManagementView::promptSearchKeyword() {
    io_.write("검색어(이름) > ");
    return io_.readLine();
}

void SampleManagementView::showSearchResults(const std::vector<Model::Sample>& samples) {
    if (samples.empty()) {
        io_.write("일치하는 시료가 없습니다\n");
        return;
    }

    showSampleList(samples);
}

void SampleManagementView::showInvalidInputMessage() {
    io_.write("잘못된 입력입니다. 다시 입력해주세요.\n");
}

}  // namespace View
