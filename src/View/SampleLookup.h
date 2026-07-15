#pragma once

// 1. 표준 라이브러리
#include <string>
#include <vector>

// 2. 프로젝트 헤더
#include "Model/Sample.h"

namespace View {

// sampleId에 대응하는 시료명을 찾는다(docs/PLAN.md Phase 9). 화면 표시 전용
// "찾지 못하면 대체 문구를 반환"하는 동작이라 Model이 아닌 View 공용 유틸로
// 둔다 - OrderApprovalView/ShipmentReleaseView에 완전 동일하게 중복되어 있던
// 함수를 통합한다(doc_temp/refactoring_check.md 2.1절(C) 근거).
std::string findSampleName(const std::vector<Model::Sample>& samples, const std::string& sampleId);

}  // namespace View
