// 1. 대응 헤더
#include "ShipmentReleaseDecision.h"

// 2. 프로젝트 헤더
#include "Model/OrderStatus.h"

namespace Controller {

Model::Order decideRelease(const Model::Order& order, const std::string& releasedAt) {
    Model::Order released = order;
    released.status = Model::OrderStatus::RELEASED;
    released.releasedAt = releasedAt;
    return released;
}

}  // namespace Controller
