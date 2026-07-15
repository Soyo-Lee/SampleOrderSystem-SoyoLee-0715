// 1. 대응 헤더
#include "ShipmentReleaseView.h"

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

ShipmentReleaseView::ShipmentReleaseView(IConsoleIO& io) : io_(io) {
}

void ShipmentReleaseView::showConfirmedOrders(const std::vector<Model::Order>& orders, const std::vector<Model::Sample>& samples) {
    io_.write("출고 가능 주문 (CONFIRMED)\n");
    io_.write("번호  주문번호    고객       시료             수량\n");

    int index = 1;
    for (const auto& order : orders) {
        std::ostringstream line;
        line << "[" << index << "]   " << order.orderId << "   " << order.customerName << "   "
             << findSampleName(samples, order.sampleId) << "   " << order.quantity << " ea\n";
        io_.write(line.str());
        ++index;
    }
}

void ShipmentReleaseView::showNoConfirmedOrders() {
    io_.write("출고 가능 주문 없음\n");
}

std::string ShipmentReleaseView::promptOrderSelection() {
    io_.write("출고할 번호 > ");
    return io_.readLine();
}

void ShipmentReleaseView::showInvalidSelection() {
    io_.write("잘못된 번호입니다. 다시 입력해주세요.\n");
}

void ShipmentReleaseView::showReleaseResult(const std::string& orderId, int quantity, const std::string& releasedAt) {
    std::ostringstream out;
    out << "출고 처리 완료.\n"
        << "주문번호  " << orderId << "\n"
        << "출고수량  " << quantity << " ea\n"
        << "처리일시  " << releasedAt << "\n"
        << "상태      " << Model::OrderStatus::CONFIRMED << " -> " << Model::OrderStatus::RELEASED << "\n";
    io_.write(out.str());
}

}  // namespace View
