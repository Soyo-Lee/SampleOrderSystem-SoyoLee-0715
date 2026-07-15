// 1. 대응 헤더
#include "ProductionCalculator.h"

// 2. 표준 라이브러리
#include <cmath>
#include <stdexcept>

namespace Domain {

ProductionPlan calculateProductionPlan(int quantity, int stockQty, double yield, double avgProductionTimeMin) {
    if (yield <= 0.0) {
        throw std::invalid_argument("yield must be greater than 0");
    }

    const int shortageQty = quantity - stockQty;
    if (shortageQty <= 0) {
        return ProductionPlan{};
    }

    const int actualProductionQty = static_cast<int>(std::ceil(shortageQty / yield));

    ProductionPlan plan;
    plan.actualProductionQty = actualProductionQty;
    plan.totalProductionTimeMin = avgProductionTimeMin * actualProductionQty;
    return plan;
}

}  // namespace Domain
