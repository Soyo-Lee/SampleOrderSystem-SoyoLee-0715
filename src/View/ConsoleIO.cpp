// 반입 출처: Mission1/ConsoleMVC (src/View/ConsoleIO.cpp).
#include "ConsoleIO.h"

// 2. 표준 라이브러리
#include <ios>
#include <iostream>

namespace View {

void ConsoleIO::write(const std::string& text) {
    std::cout << text;
}

std::string ConsoleIO::readLine() {
    std::string line;
    if (!std::getline(std::cin, line)) {
        // 표준 입력이 끊기면(EOF, 파이프 종료 등) Controller가 어느 입력 루프에
        // 있든 즉시 종료로 전환할 수 있도록 예외로 신호를 보낸다.
        throw std::ios_base::failure("standard input closed (EOF)");
    }
    return line;
}

}  // namespace View
