# C++ Code Convention

이 프로젝트의 C++ 코드 작성 표준입니다.  
C++20 기준, Visual Studio 2026 (v145) 환경을 대상으로 합니다.

---

## 1. 네이밍 규칙

### 1.1 일반 원칙

| 대상              | 규칙             | 예시                          |
|-------------------|------------------|-------------------------------|
| 클래스 / 구조체   | `PascalCase`     | `JsonParser`, `DataRecord`    |
| 메서드 / 함수     | `camelCase`      | `parseValue()`, `getRecords()`|
| 멤버 변수         | `camelCase_`     | `records_`, `dataDir_`        |
| 지역 변수         | `camelCase`      | `itemCount`, `filePath`       |
| 상수 / enum 값    | `UPPER_SNAKE`    | `MAX_COLS`, `Type::NULL_VALUE`|
| 네임스페이스      | `lower_snake`    | `namespace color`             |
| 파일 이름         | `PascalCase`     | `JsonParser.h`, `Monitor.cpp` |

### 1.2 bool 변수

```cpp
// 긍정형으로 명명
bool isLoaded = false;
bool hasError = true;
bool canRefresh = true;
```

### 1.3 약어 사용

```cpp
// 잘 알려진 약어는 일관성 있게 사용
std::string jsonStr;    // JSON → json
int maxCols;            // Maximum → max
std::string uiLabel;    // User Interface → ui
```

---

## 2. 파일 구조

### 2.1 헤더 파일 (.h)

```cpp
#pragma once                        // include guard

// 1. 표준 라이브러리
#include <string>
#include <vector>

// 2. 프로젝트 헤더
#include "JsonParser.h"

// 3. 클래스 선언
class Monitor {
public:
    // 생성자 / 소멸자
    explicit Monitor(const std::string& dataDir);
    ~Monitor() = default;

    // 복사/이동 제어 (필요 시 명시)
    Monitor(const Monitor&) = delete;
    Monitor& operator=(const Monitor&) = delete;

    // public 인터페이스

private:
    // 멤버 변수 (하단 배치)
    std::string dataDir_;
};
```

### 2.2 소스 파일 (.cpp)

```cpp
// 1. 대응 헤더
#include "Monitor.h"

// 2. 표준 라이브러리
#include <fstream>
#include <algorithm>

// 3. 구현
```

---

## 3. 클래스 설계

### 3.1 접근 지정자 순서

```cpp
class Foo {
public:
    // 타입 / using 선언
    // 생성자 / 소멸자
    // 정적 팩터리 메서드
    // public 메서드

protected:
    // protected 메서드

private:
    // private 메서드
    // 멤버 변수
};
```

### 3.2 생성자

```cpp
// 단일 인자 생성자는 explicit
explicit JsonParser(const std::string& src);

// 멤버 초기화 리스트 사용
Monitor::Monitor(const std::string& dataDir)
    : dataDir_(dataDir)
    , records_()
    , refreshCount_(0) {
}
```

### 3.3 Rule of Five

```cpp
class Resource {
public:
    Resource();
    ~Resource();
    Resource(const Resource&) = delete;             // 복사 금지
    Resource& operator=(const Resource&) = delete;  // 복사 대입 금지
    Resource(Resource&&) noexcept;                  // 이동
    Resource& operator=(Resource&&) noexcept;       // 이동 대입
};
```

---

## 4. 스타일

### 4.1 들여쓰기 및 중괄호

```cpp
// 4 Space 들여쓰기 (탭 금지)
// 중괄호는 같은 줄 (K&R 스타일)
if (condition) {
    doSomething();
} else {
    doOther();
}

// 단일 문장도 중괄호 사용 (생략 금지)
for (const auto& rec : records_) {
    process(rec);
}
```

### 4.2 포인터 / 참조

```cpp
// & / * 는 타입에 붙임
std::string& name;
const JsonValue* ptr;

// 소유권이 없는 참조: const ref
void display(const DataRecord& rec);

// 선택적 소유: std::optional
std::optional<JsonValue> tryParse(const std::string& src);

// 소유: std::unique_ptr
std::unique_ptr<Monitor> monitor;
```

### 4.3 auto 사용

```cpp
// 타입이 명백할 때 사용
auto it = records_.begin();
auto [key, val] = *objIt;           // structured binding

// 타입이 불명확하면 명시
std::vector<std::string> headers = getHeaders();

// 범위 기반 for
for (const auto& [k, v] : obj.asObject()) { ... }
```

### 4.4 람다

```cpp
// 짧은 람다: 한 줄
auto isOnline = [](const DataRecord& r) { return !r.hasError; };

// 긴 람다: 여러 줄, 명시적 반환 타입
auto filter = [&threshold](const DataRecord& r) -> bool {
    return r.itemCount > threshold;
};
```

---

## 5. 현대 C++ 관용구

### 5.1 범위 기반 이동

```cpp
// 컨테이너 이동으로 복사 방지
void Monitor::addRecord(DataRecord rec) {
    records_.push_back(std::move(rec));
}
```

### 5.2 RAII

```cpp
// 리소스는 생성자에서 획득, 소멸자에서 해제
// 원시 포인터 대신 스마트 포인터 사용
std::unique_ptr<FileHandle> handle = std::make_unique<FileHandle>(path);
```

### 5.3 std::filesystem (C++20)

```cpp
#include <filesystem>
namespace fs = std::filesystem;

fs::path dataPath = fs::path(dataDir_) / filename;
if (fs::exists(dataPath)) { ... }
auto modTime = fs::last_write_time(dataPath);
```

### 5.4 구조적 바인딩 (C++20)

```cpp
for (const auto& [key, value] : jsonObj.asObject()) {
    std::cout << key << ": " << value.toDisplayString() << "\n";
}
```

---

## 6. 에러 처리

```cpp
// 파싱 오류: 예외 사용
class JsonParseError : public std::runtime_error {
public:
    explicit JsonParseError(const std::string& msg)
        : std::runtime_error(msg) {}
};

// 파일 I/O: 에러 상태 반환 (예외 대신)
struct LoadResult {
    bool        success;
    std::string errorMsg;
    JsonValue   value;
};
```

---

## 7. 주석

```cpp
// WHY를 설명하는 주석만 작성 (WHAT은 코드로)
// 잘못된 예: i 증가
++i;



// 함수 문서: 비자명한 사전 조건만 기록
// Precondition: src must be valid UTF-8 encoded JSON
JsonValue JsonParser::parse(const std::string& src);
```

---

## 8. 금지 사항

```cpp
// using namespace std;  금지 (전역 네임스페이스 오염)
// C 스타일 캐스트 금지
int x = (int)val;          // X
int x = static_cast<int>(val); // O

// NULL 사용 금지 → nullptr
ptr = NULL;   // X
ptr = nullptr; // O

// #define 상수 금지 → constexpr
#define MAX_SIZE 100   // X
constexpr int kMaxSize = 100; // O

// 전역 변수 금지 (constexpr 상수 제외)
```

---

## 9. 빌드 경고

Level 3 (`/W3`) 이상에서 경고 없이 빌드되어야 합니다.  
새로운 경고는 억제(`#pragma warning(disable)`) 대신 코드를 수정하여 해결합니다.
