// 반입 출처: Mission1/ConsoleMVC (tests/TestSupport/FakeConsoleIO.h) — 콘솔 I/O를
// 인터페이스로 추상화했으므로 테스트에서는 실제 stdin/stdout 대신 이 대역을 사용한다
// (CLAUDE.md 2절, docs/SPEC.md ADR-002).
#pragma once

// 1. 표준 라이브러리
#include <deque>
#include <ios>
#include <string>
#include <vector>

// 2. 프로젝트 헤더
#include "View/IConsoleIO.h"

namespace TestSupport {

class FakeConsoleIO : public View::IConsoleIO {
public:
    FakeConsoleIO() = default;
    ~FakeConsoleIO() override = default;

    FakeConsoleIO(const FakeConsoleIO&) = delete;
    FakeConsoleIO& operator=(const FakeConsoleIO&) = delete;

    // 테스트 시나리오용 입력을 순서대로 등록한다.
    void enqueueInput(const std::string& line) {
        inputs_.push_back(line);
    }

    void write(const std::string& text) override {
        writtenText_ += text;
        outputs_.push_back(text);
    }

    // 큐가 빈 상태에서 readLine()이 호출되면 기본적으로 "0"(종료)을 반환해
    // 무한 루프 없이 테스트가 끝나도록 한다. simulateEofWhenEmpty(true)를
    // 호출해두면 대신 실제 ConsoleIO::readLine()의 EOF 계약(std::ios_base::
    // failure 던짐)을 재현할 수 있다.
    std::string readLine() override {
        if (inputs_.empty()) {
            if (eofWhenEmpty_) {
                throw std::ios_base::failure("fake standard input closed (EOF)");
            }
            return "0";
        }
        const std::string line = inputs_.front();
        inputs_.pop_front();
        return line;
    }

    void simulateEofWhenEmpty(bool shouldThrow) {
        eofWhenEmpty_ = shouldThrow;
    }

    const std::string& allOutput() const {
        return writtenText_;
    }

    const std::vector<std::string>& outputs() const {
        return outputs_;
    }

private:
    std::deque<std::string> inputs_;
    std::vector<std::string> outputs_;
    std::string writtenText_;
    bool eofWhenEmpty_ = false;
};

}  // namespace TestSupport
