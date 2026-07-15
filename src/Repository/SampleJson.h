#pragma once

// 2. 프로젝트 헤더
#include "Json/JsonValue.h"
#include "Model/Sample.h"

namespace Repository {

// Model::Sample -> JsonValue(Object) 직렬화. docs/SPEC.md 2.1절 필드를 그대로 반영한다.
JsonValue toJson(const Model::Sample& sample);

// JsonValue(Object) -> Model::Sample 역직렬화. 필드가 누락된 손상 레코드가 와도
// 예외를 던지지 않고 Model::Sample의 기본값을 사용한다(CLAUDE.md 6절 방어적 처리).
Model::Sample sampleFromJson(const JsonValue& json);

}  // namespace Repository
