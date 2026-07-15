// 반입 출처: Mission1/ConsoleMVC (src/View/ConsoleIO.h).
#pragma once

// 2. 프로젝트 헤더
#include "IConsoleIO.h"

namespace View {

// IConsoleIO의 실제 콘솔(stdin/stdout) 구현. 실행 파일(main.cpp)에서만 생성된다.
class ConsoleIO : public IConsoleIO {
public:
    ConsoleIO() = default;
    ~ConsoleIO() override = default;

    ConsoleIO(const ConsoleIO&) = delete;
    ConsoleIO& operator=(const ConsoleIO&) = delete;

    void write(const std::string& text) override;
    std::string readLine() override;
};

}  // namespace View
