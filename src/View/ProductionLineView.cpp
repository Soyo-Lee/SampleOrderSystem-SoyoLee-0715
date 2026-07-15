// 1. 대응 헤더
#include "ProductionLineView.h"

namespace View {

ProductionLineView::ProductionLineView(IConsoleIO& io) : io_(io) {
}

void ProductionLineView::showQueue(const std::vector<ProductionQueueItemDisplay>& items) {
    if (items.empty()) {
        showEmptyQueue();
        return;
    }

    io_.write("생산라인 1개 (단일 라인)\n\n");

    io_.write("현재 처리 중\n");
    const ProductionQueueItemDisplay& current = items.front();
    io_.write(" 주문번호 " + current.orderId + "  시료 " + current.sampleName + "\n");
    io_.write(" 실생산량 " + std::to_string(current.quantity) + " ea  진행률 " +
              std::to_string(current.progressPercent) + "%  완료 예정 " + current.expectedCompletionDisplay + "\n");

    if (items.size() > 1) {
        io_.write("\n대기 중인 주문 (FIFO 순)\n");
        for (std::size_t i = 1; i < items.size(); ++i) {
            const ProductionQueueItemDisplay& waiting = items[i];
            io_.write(" " + std::to_string(i) + "  " + waiting.orderId + "  " + waiting.sampleName + "  실생산량 " +
                      std::to_string(waiting.quantity) + " ea  예상 완료 " + waiting.expectedCompletionDisplay + "\n");
        }
    }
}

void ProductionLineView::showEmptyQueue() {
    io_.write("생산 대기 없음\n");
}

}  // namespace View
