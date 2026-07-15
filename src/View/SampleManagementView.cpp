// 1. 대응 헤더
#include "SampleManagementView.h"

// TDD Red 단계용 최소 스텁 — 컴파일/링크만 되게 하고 아직 실제 화면 출력 로직은
// 구현하지 않는다. 이후 Green 단계에서 채운다.
namespace View {

SampleManagementView::SampleManagementView(IConsoleIO& io) : io_(io) {
}

void SampleManagementView::showMenu() {
}

std::string SampleManagementView::promptMenuChoice() {
    return io_.readLine();
}

std::string SampleManagementView::promptSampleId() {
    return io_.readLine();
}

std::string SampleManagementView::promptSampleName() {
    return io_.readLine();
}

std::string SampleManagementView::promptAvgProductionTimeMin() {
    return io_.readLine();
}

std::string SampleManagementView::promptYield() {
    return io_.readLine();
}

std::string SampleManagementView::promptInitialStockQty() {
    return io_.readLine();
}

void SampleManagementView::showRegisterSuccess(const Model::Sample& /*sample*/) {
}

void SampleManagementView::showDuplicateIdError(const std::string& /*id*/) {
}

void SampleManagementView::showInvalidNumberError(const std::string& /*fieldLabel*/) {
}

void SampleManagementView::showInvalidYieldError() {
}

void SampleManagementView::showSampleList(const std::vector<Model::Sample>& /*samples*/) {
}

std::string SampleManagementView::promptSearchKeyword() {
    return io_.readLine();
}

void SampleManagementView::showSearchResults(const std::vector<Model::Sample>& /*samples*/) {
}

void SampleManagementView::showInvalidInputMessage() {
}

}  // namespace View
