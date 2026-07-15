// 반입 출처: Mission1/DataMonitor (src/View/ConsoleEncoding.h).
#pragma once

namespace View {

// 콘솔 입출력 코드페이지를 UTF-8로 맞춘다 (docs/SPEC.md ADR-006).
// main()과 한글 출력 스모크 테스트 양쪽에서 호출한다.
void configureConsoleForUtf8();

}  // namespace View
