// 1. 대응 헤더
#include "OrderStatus.h"

// 2. 표준 라이브러리
#include <array>

namespace Model {
namespace OrderStatus {

bool isValid(const std::string& status) {
    static constexpr std::array<const char*, 5> kKnownStatuses = {
        RESERVED, REJECTED, PRODUCING, CONFIRMED, RELEASED,
    };
    for (const char* known : kKnownStatuses) {
        if (status == known) {
            return true;
        }
    }
    return false;
}

}  // namespace OrderStatus
}  // namespace Model
