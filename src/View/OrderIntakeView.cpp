// 1. 대응 헤더
#include "OrderIntakeView.h"

namespace View {

OrderIntakeView::OrderIntakeView(IConsoleIO& io) : io_(io) {
}

void OrderIntakeView::showHeader() {
    io_.write("[2] 시료 주문\n");
}

std::string OrderIntakeView::promptSampleId() {
    io_.write("시료 ID    > ");
    return io_.readLine();
}

std::string OrderIntakeView::promptCustomerName() {
    io_.write("고객명     > ");
    return io_.readLine();
}

std::string OrderIntakeView::promptQuantity() {
    io_.write("주문 수량  > ");
    return io_.readLine();
}

void OrderIntakeView::showSampleNotFound(const std::string& sampleId) {
    io_.write("존재하지 않는 시료 ID입니다: " + sampleId + "\n");
}

void OrderIntakeView::showInvalidQuantity() {
    io_.write("주문 수량은 1 이상의 정수여야 합니다.\n");
}

void OrderIntakeView::showConfirmation(const Model::Sample& sample, const std::string& customerName, int quantity) {
    io_.write("\n입력 내용 확인\n");
    io_.write("시료   " + sample.name + " (" + sample.id + ")\n");
    io_.write("고객   " + customerName + "\n");
    io_.write("수량   " + std::to_string(quantity) + " ea\n\n");
}

std::string OrderIntakeView::promptConfirmChoice() {
    io_.write("[Y] 예약 접수  [N] 취소\n");
    io_.write("선택 > ");
    return io_.readLine();
}

void OrderIntakeView::showCancelled() {
    io_.write("주문 접수가 취소되었습니다.\n");
}

void OrderIntakeView::showIntakeSuccess(const Model::Order& order) {
    io_.write("\n예약 접수 완료.\n");
    io_.write("주문번호   " + order.orderId + "\n");
    io_.write("현재 상태  " + order.status + "\n");
}

}  // namespace View
