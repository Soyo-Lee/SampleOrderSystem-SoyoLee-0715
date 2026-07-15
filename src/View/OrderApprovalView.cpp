// 1. 대응 헤더
#include "OrderApprovalView.h"

// 2. 표준 라이브러리
#include <sstream>

// 3. 프로젝트 헤더
#include "Model/OrderStatus.h"

namespace View {

namespace {

// orders와 대응하는 시료명을 찾는다. 없으면 "(알 수 없는 시료)"로 표시한다.
std::string findSampleName(const std::vector<Model::Sample>& samples, const std::string& sampleId) {
    for (const auto& sample : samples) {
        if (sample.id == sampleId) {
            return sample.name;
        }
    }
    return "(알 수 없는 시료)";
}

}  // namespace

OrderApprovalView::OrderApprovalView(IConsoleIO& io) : io_(io) {
}

void OrderApprovalView::showReservedOrders(const std::vector<Model::Order>& orders, const std::vector<Model::Sample>& samples) {
    io_.write("승인 대기 중인 예약 목록 (RESERVED)\n");
    io_.write("번호  주문번호    고객         시료           수량    상태\n");

    int index = 1;
    for (const auto& order : orders) {
        std::ostringstream line;
        line << "[" << index << "]   " << order.orderId << "   " << order.customerName << "   "
             << findSampleName(samples, order.sampleId) << "   " << order.quantity << " ea   " << order.status << "\n";
        io_.write(line.str());
        ++index;
    }
}

void OrderApprovalView::showNoReservedOrders() {
    io_.write("승인 대기 중인 예약 주문이 없습니다.\n");
}

std::string OrderApprovalView::promptOrderSelection() {
    io_.write("승인/거절할 번호 > ");
    return io_.readLine();
}

void OrderApprovalView::showInvalidSelection() {
    io_.write("잘못된 번호입니다. 다시 입력해주세요.\n");
}

void OrderApprovalView::showSufficientStock(const std::string& sampleName, int stockQty, int quantity) {
    std::ostringstream out;
    out << "재고 확인 중...\n"
        << "시료      " << sampleName << "   현재 재고 " << stockQty << " ea\n"
        << "주문 수량 " << quantity << " ea             재고 충분\n";
    io_.write(out.str());
}

void OrderApprovalView::showInsufficientStock(const std::string& sampleName, int stockQty, int quantity, int shortageQty,
    int actualProductionQty, double totalProductionTimeMin) {
    std::ostringstream out;
    out << "재고 확인 중...\n"
        << "시료      " << sampleName << "   현재 재고 " << stockQty << " ea\n"
        << "주문 수량 " << quantity << " ea             부족분 " << shortageQty << " ea <- 이 수량만 생산\n\n"
        << "재고 부족. 부족분 " << shortageQty << " ea 승인하시겠습니까? (실생산량 " << actualProductionQty << " ea / "
        << totalProductionTimeMin << " min)\n";
    io_.write(out.str());
}

std::string OrderApprovalView::promptApproveOrReject() {
    io_.write("[Y] 승인  [N] 주문 거절\n선택 > ");
    return io_.readLine();
}

void OrderApprovalView::showInvalidDecision() {
    io_.write("잘못된 입력입니다. [Y] 승인 또는 [N] 거절 중 하나를 입력해주세요.\n");
}

void OrderApprovalView::showConfirmedResult(const std::string& orderId) {
    std::ostringstream out;
    out << "승인 완료.\n"
        << "상태 변경  RESERVED -> " << Model::OrderStatus::CONFIRMED << "\n"
        << "주문번호   " << orderId << "\n";
    io_.write(out.str());
}

void OrderApprovalView::showProducingResult(const std::string& orderId, int actualProductionQty) {
    std::ostringstream out;
    out << "승인 완료.\n"
        << "상태 변경  RESERVED -> " << Model::OrderStatus::PRODUCING << "\n"
        << "주문번호   " << orderId << "\n"
        << "실 생산량  " << actualProductionQty << " ea\n";
    io_.write(out.str());
}

void OrderApprovalView::showRejectedResult(const std::string& orderId) {
    std::ostringstream out;
    out << "거절 완료.\n"
        << "상태 변경  RESERVED -> " << Model::OrderStatus::REJECTED << "\n"
        << "주문번호   " << orderId << "\n";
    io_.write(out.str());
}

}  // namespace View
