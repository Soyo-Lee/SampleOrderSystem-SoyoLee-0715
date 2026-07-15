// 1. 대응 헤더
#include "SampleManagementController.h"

// TDD Red 단계용 최소 스텁 — run()이 아무 것도 하지 않고 즉시 반환한다. 아직
// 메뉴 분기/등록/조회/검색 로직을 구현하지 않았다(Green 단계에서 채운다).
namespace Controller {

SampleManagementController::SampleManagementController(View::SampleManagementView& view,
                                                         Repository::SampleRepository& repository)
    : view_(view), repository_(repository) {
}

void SampleManagementController::run() {
}

SampleManagementController::MenuChoice SampleManagementController::parseMenuChoice(
    const std::string& /*rawInput*/) const {
    return MenuChoice::BACK;
}

void SampleManagementController::handleRegister() {
}

void SampleManagementController::handleList() {
}

void SampleManagementController::handleSearch() {
}

}  // namespace Controller
