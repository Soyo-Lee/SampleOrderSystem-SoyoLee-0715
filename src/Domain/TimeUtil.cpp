// 1. 대응 헤더
#include "TimeUtil.h"

// 2. 표준 라이브러리
#include <ctime>
#include <iomanip>
#include <sstream>

namespace Domain {

std::string toIso8601(std::chrono::system_clock::time_point tp) {
    const std::time_t t = std::chrono::system_clock::to_time_t(tp);
    std::tm tmValue{};
    gmtime_s(&tmValue, &t);

    std::ostringstream oss;
    oss << std::put_time(&tmValue, "%Y-%m-%dT%H:%M:%S");
    return oss.str();
}

std::optional<std::chrono::system_clock::time_point> parseIso8601(const std::string& text) {
    std::tm tmValue{};
    std::istringstream iss(text);
    iss >> std::get_time(&tmValue, "%Y-%m-%dT%H:%M:%S");
    if (iss.fail()) {
        return std::nullopt;
    }

    // 형식은 맞지만 뒤에 남는 문자가 있으면(예: "...-extra") 잘못된 입력으로 취급한다.
    char trailing = '\0';
    if (iss.get(trailing)) {
        return std::nullopt;
    }

    const std::time_t t = _mkgmtime(&tmValue);
    if (t == -1) {
        return std::nullopt;
    }
    return std::chrono::system_clock::from_time_t(t);
}

}  // namespace Domain
