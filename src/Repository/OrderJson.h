#pragma once

// 2. 프로젝트 헤더
#include "Json/JsonValue.h"
#include "Model/Order.h"

namespace Repository {

// Model::Order -> JsonValue(Object) 직렬화. docs/SPEC.md 2.2절 필드를 그대로 반영한다.
// nullopt인 actualProductionQty/productionQueuedAt은 JSON null로 기록한다.
JsonValue toJson(const Model::Order& order);

// JsonValue(Object) -> Model::Order 역직렬화. null 또는 누락된 optional 필드는
// std::nullopt으로, 그 외 필수 필드 누락(손상 레코드)은 기본값으로 처리한다
// (예외를 던지지 않는다 - CLAUDE.md 6절 방어적 처리).
Model::Order orderFromJson(const JsonValue& json);

}  // namespace Repository
