// 반입 출처: Mission1/ConsoleMVC (src/View/IConsoleIO.h) — 콘솔 입출력 추상화 인터페이스.
#pragma once

// 1. 표준 라이브러리
#include <string>

namespace View {

// 콘솔 입출력을 추상화하는 인터페이스. View는 이 인터페이스에만 의존해
// 실제 stdin/stdout 대신 테스트용 대체 구현을 주입받을 수 있다
// (CLAUDE.md 2절, docs/SPEC.md ADR-002 — 외부 의존성만 추상화).
class IConsoleIO {
public:
    virtual ~IConsoleIO() = default;

    // 표준 출력에 한 줄을 쓴다. 줄바꿈은 호출자가 text에 포함해야 한다.
    virtual void write(const std::string& text) = 0;

    // 표준 입력에서 한 줄을 읽어 반환한다. 입력 스트림이 끊기면(EOF 등) 값을
    // 반환하는 대신 std::ios_base::failure를 던져야 한다 — 호출자가 어느
    // 입력 루프에 있든 즉시 종료로 전환할 수 있게 하기 위함이다.
    virtual std::string readLine() = 0;
};

}  // namespace View
