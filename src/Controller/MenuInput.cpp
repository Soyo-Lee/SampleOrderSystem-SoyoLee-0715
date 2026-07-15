// 1. 대응 헤더
#include "MenuInput.h"

// 2. 표준 라이브러리
#include <exception>

namespace Controller {

std::optional<int> tryParseInt(const std::string& rawInput) {
    if (rawInput.empty()) {
        return std::nullopt;
    }
    try {
        std::size_t consumed = 0;
        const int parsed = std::stoi(rawInput, &consumed);
        if (consumed != rawInput.size()) {
            return std::nullopt;
        }
        return parsed;
    } catch (const std::exception&) {
        return std::nullopt;
    }
}

std::optional<int> tryParseIntAtLeast(const std::string& rawInput, int minInclusive) {
    const auto parsed = tryParseInt(rawInput);
    if (!parsed.has_value() || parsed.value() < minInclusive) {
        return std::nullopt;
    }
    return parsed;
}

std::optional<std::size_t> tryParseListSelection(const std::string& rawInput, std::size_t listSize) {
    const auto parsed = tryParseInt(rawInput);
    if (!parsed.has_value() || parsed.value() < 1 || static_cast<std::size_t>(parsed.value()) > listSize) {
        return std::nullopt;
    }
    return static_cast<std::size_t>(parsed.value() - 1);
}

}  // namespace Controller
