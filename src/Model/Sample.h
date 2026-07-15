#pragma once

// 1. 표준 라이브러리
#include <string>

namespace Model {

// docs/SPEC.md 2.1절 도메인 모델. 순수 데이터 구조체이며 I/O나 검증 로직을
// 갖지 않는다(계층 책임: Model = 순수 데이터, 직렬화/영속화는 Repository 계층).
struct Sample {
    std::string id;
    std::string name;
    double avgProductionTimeMin = 0.0;
    double yield = 0.0;
    int stockQty = 0;
};

}  // namespace Model
