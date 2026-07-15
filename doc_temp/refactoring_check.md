# 리팩토링 점검 보고서 — SOLID 원칙 관점

> **갱신(Phase 8 완료 시점)**: 이 문서가 3절에서 "지금 당장 고칠 가치가 있는
> 것"으로 분류한 3개 항목(정수 파싱 관용구 통합/상태 필터 통합/
> `findSampleName` 통합)은 `docs/PLAN.md` **Phase 9(코드 스멜 정리)**로
> 이관해 별도 진행한다 — Phase 8은 메인 메뉴 배선/전체 플로우 검증에 집중하고,
> 이 문서가 제안한 순수 리팩토링(외부 동작 불변)은 그 자체로 별도 Red-Green-
> Refactor 사이클을 거치는 것이 TDD 원칙에 맞다고 판단했다.
>
> **갱신(Phase 9 완료)**: 위 3개 항목 모두 처리 완료 —
> `Controller::MenuInput`(정수 파싱), `Model::filterByStatus`(상태 필터),
> `View::findSampleName`(시료명 조회)으로 각각 통합했고, 신규 유틸 자체의
> 단위 테스트 19개를 추가한 뒤 기존 Controller/View 테스트는 한 줄도 고치지
> 않고 전체 회귀 245/245 PASS를 확인했다(외부 동작 유지 원칙 충족). 아래
> 2.1절의 제안 코드는 실제 구현과 세부 함수명/위치가 정확히 일치한다.

## 0. 개요

- **검토 범위**: `src/` 전체(Model/Repository/Repository/Json/Aggregator/Domain/
  Controller/View, `main.cpp`) 및 `docs/SPEC.md`, `docs/PLAN.md`.
- **기준**: `C:\sm4721.lee\CleanCode교안_요약.md` 4일차("SOLID 5원칙")·5일차
  ("SOLID 심화, 코드 스멜 분류") 절. SRP/OCP/LSP/ISP/DIP 5원칙과 코드 스멜
  분류(Long Method, Large Class, Speculative Generality, Data Clumps, Long
  Parameter List, Primitive Obsession, Divergent Change, Shotgun Surgery,
  Message Chains, Middle Man)를 기준으로 삼았다.
- **성격**: 읽기 전용 검토. 코드는 수정하지 않았다.
- **배경 정보**: 이 저장소는 `docs/PLAN.md` "병렬 진행 가이드"에 따라 Phase
  2~7(시료 관리/주문 접수/승인·거절/생산 라인/출고/모니터링)을 서로 다른 git
  worktree(트랙 A~F)에서 독립적으로 개발했다. Phase 1에서 확정한 공유 모델/
  순수 함수만 참조하고 서로의 Controller/View 완성을 기다리지 않는 구조였으므로,
  같은 패턴(목록 필터링, 번호 파싱, 시료명 조회)이 여러 트랙에서 각자 재발명됐을
  가능성이 처음부터 구조적으로 내재해 있었다 — 실제로 아래 2단계 검토에서 이
  가설이 확인되었다.

---

## 1. SOLID 5원칙별 검토

### 1.1 SRP (단일 책임 원칙)

**위반 없음 — 근거**: Controller/View/Repository/Aggregator/Domain 계층 분리가
전반적으로 잘 지켜지고 있다.
- `src/Controller/OrderApprovalController.cpp`는 오케스트레이션(목록 조회 →
  선택 → 판정 호출 → 영속화 → 결과 표시)만 담당하고, 실제 승인/거절 판정 로직은
  `src/Controller/OrderApprovalDecision.cpp`(순수 함수, I/O 없음)에 분리되어
  있다. `ShipmentReleaseController`/`ShipmentReleaseDecision`도 동일 패턴.
- `src/Domain/ProductionCalculator.cpp`, `src/Domain/TimeUtil.cpp`,
  `src/Domain/ProductionProgressRecalculator.cpp`는 모두 시스템 시계를 직접
  호출하지 않는 순수 함수/모듈로 분리되어 있어 "현재 시각"이라는 외부 의존성이
  Controller 계층(`ProductionLineController.cpp:58`,
  `OrderApprovalController.cpp` nowProvider_ 호출부)에만 고여 있다.
- `Model::Sample`(`src/Model/Sample.h`), `Model::Order`(`src/Model/Order.h`)는
  검증/직렬화 로직이 전혀 없는 순수 데이터 구조체로 유지되고 있다(주석에도 명시).

**경미한 관찰(리팩토링까지는 불필요)**: `SampleManagementController::handleRegister`
(`src/Controller/SampleManagementController.cpp:102-145`, 약 44줄)는 ID 중복 검사
→ 이름 입력 → 평균생산시간 파싱 → 수율 파싱/검증 → 초기재고 파싱 → 조합 →
저장까지 5단계를 한 함수가 담당해 Long Method 초입 단계다. 다만 각 단계가
단순 위임+가드절 구조라 아직 "여러 책임"이라 부를 정도는 아니며, 코드 스멜
절(2.2)에서 별도로 다룬다.

### 1.2 OCP (개방-폐쇄 원칙)

**부분 위반 소지 — 근거**: `Model::OrderStatus`(`src/Model/OrderStatus.h:14-18`)는
상태값을 `enum class`가 아닌 `constexpr const char*` 문자열 상수로 고정했고,
`Aggregator/OrderStatusSummary.cpp:10-18`, `Aggregator/StockStatus.cpp:11-13`,
`Aggregator/ProductionQueue.cpp:15`, `Controller/OrderApprovalController.cpp:21`,
`Controller/ShipmentReleaseController.cpp:19` 등 최소 5곳에서 상태값을 문자열
`if/else` 비교로 직접 검사한다. 새 상태(예: 요구사항 변경으로 "CANCELLED" 추가)가
생기면 이 5곳을 모두 찾아 고쳐야 한다 — 이는 원칙적으로 OCP보다 "Shotgun Surgery"
코드 스멜에 더 가깝다(2.2절에서 다시 다룸).

다만 이는 **PLAN 문서가 의도적으로 선택한 트레이드오프**다(`docs/PLAN.md`
Phase 1: "Aggregator가 이미 문자열 비교로 구현돼 있어 하위 호환을 위해 enum class로
바꾸지 않고 유효 상태 문자열 5종을 freeze"). 4개 PoC(Mission1/DataMonitor) 이식
코드와의 호환을 우선한 결정이므로, 지금 당장 `enum class`로 전면 교체를
제안하지는 않는다 — 다만 상태가 실제로 하나 더 늘어나는 다음 요구사항이 오면(즉
"두 번째 변경"이 발생하면) 그 시점에 `OrderStatus`를 열거형 + `switch`(컴파일러가
누락 케이스를 경고)로 승격하는 것을 권장한다. 우선순위 절 참고.

**위반 없음 — 근거(반례)**: `Repository::ICrudRepository`(`src/Repository/
ICrudRepository.h`)를 두고 `JsonFileRepository`가 이를 구현하는 구조는 저장
방식(파일/DB 등)이 늘어나도 `ICrudRepository`를 구현하는 새 클래스만 추가하면
되므로 OCP를 satisfy한다.

### 1.3 LSP (리스코프 치환 원칙)

**위반 없음 — 근거**: 상속 관계가 `IConsoleIO ← ConsoleIO`(`src/View/ConsoleIO.h`),
`ICrudRepository ← JsonFileRepository`(`src/Repository/JsonFileRepository.h`)
두 곳뿐이며, 두 구현 모두 기반 인터페이스의 계약(`write`/`readLine`,
`Create`/`ReadAll`/`ReadById`/`Update`/`Delete`)을 그대로 이행하고 사전조건을
강화하거나 사후조건을 약화하지 않는다. `IConsoleIO::readLine()`의 "EOF 시
`std::ios_base::failure`를 던져야 한다"는 계약(`src/View/IConsoleIO.h:19-21`)도
`ConsoleIO`뿐 아니라 테스트용 Fake 구현(`FakeConsoleIO`, PLAN Phase 0 스모크
테스트 언급)이 동일하게 지키는 것으로 문서화되어 있다. 위반 사례를 발견하지
못했다.

### 1.4 ISP (인터페이스 분리 원칙)

**위반 없음 — 근거**: `IConsoleIO`는 `write`/`readLine` 2개 메서드만 가진 최소
인터페이스이고(`src/View/IConsoleIO.h`), `ICrudRepository`도 CRUD 4개 메서드로
구성이 단순하다. 거대 인터페이스나 "일부 클라이언트만 쓰는 메서드 때문에 다른
클라이언트가 억지로 구현해야 하는" 사례는 없었다.

각 메뉴별 View(`OrderApprovalView`, `ShipmentReleaseView`,
`SampleManagementView` 등)가 하나의 거대 View 인터페이스로 묶이지 않고 메뉴별로
독립 클래스로 분리되어 있는 점도 ISP 관점에서 바람직하다(클라이언트별 전용
인터페이스 원칙에 부합).

### 1.5 DIP (의존관계 역전 원칙)

**부분 위반 소지 — 근거**: `Repository::SampleRepository`(`src/Repository/
SampleRepository.h:29`)와 `Repository::OrderRepository`(`src/Repository/
OrderRepository.h:27`)가 추상 `ICrudRepository`가 아니라 구체 클래스
`JsonFileRepository`를 `std::unique_ptr<JsonFileRepository>`로 직접 소유한다.
`Controller`들은 다시 이 `SampleRepository`/`OrderRepository` "구체 클래스"에
직접 의존한다(예: `OrderApprovalController.h:8-9`가 `Repository/OrderRepository.h`,
`Repository/SampleRepository.h`를 직접 include). 즉 상위 모듈(Controller)이
추상이 아니라 구체 저장소 클래스에 의존하는 구조다.

다만 이 프로젝트 규모(단일 파일 기반 JSON 저장소, 대체 구현체 없음)에서는 이
결합이 실질적 문제를 일으키지 않는다 — 테스트에서도 실제
`SampleRepository`/`OrderRepository`를 고정 fixture 파일로 실행하는 통합 테스트
방식을 택했다(`docs/PLAN.md` Phase 4/7 완료 기록, "ADR-002 준수"). `IConsoleIO`
같은 외부 의존성(콘솔 I/O)은 이미 인터페이스로 추상화되어 있고 파일 I/O
자체는 ADR-002가 "mock 대상 후보"로만 남겨뒀지 강제하지 않았으므로, 지금
`ISampleRepository`/`IOrderRepository` 인터페이스를 추가로 뽑아내는 것은
현재 요구사항 대비 과설계(Speculative Generality) 소지가 있다. **지금 당장
고칠 항목이 아니라, "두 번째 저장 방식(DB 등)이 실제로 요구될 때" 인터페이스를
추출하는 것으로 우선순위를 낮춘다.**

**위반 없음 — 근거(반례)**: `Repository::JsonFileRepository ← ICrudRepository`
관계 자체는 DIP를 satisfy하는 설계다(저장 방식을 추상 인터페이스 뒤에 숨김).
`main.cpp`도 `View::ConsoleIO`라는 구체 클래스를 Composition Root(진입점)에서만
생성해 `IConsoleIO&`로 하위에 주입하는 방식(생성자 주입)을 지키고 있다.

---

## 2. 코드 스멜

### 2.1 중복 함수 — Controller 간 필터링/번호 파싱 로직 (핵심 발견)

**(A) `tryParseSelection` — 완전 동일 중복 (2회, Rule of Three 근접)**

- `src/Controller/OrderApprovalController.cpp:29-41`
- `src/Controller/ShipmentReleaseController.cpp:27-39`

두 파일의 익명 네임스페이스 내부 함수가 **문자 그대로 동일**하다.

```cpp
// 두 파일에 각각 그대로 존재
bool tryParseSelection(const std::string& rawInput, std::size_t listSize, std::size_t& outIndex) {
    try {
        std::size_t consumed = 0;
        const int parsed = std::stoi(rawInput, &consumed);
        if (consumed != rawInput.size() || parsed < 1 || static_cast<std::size_t>(parsed) > listSize) {
            return false;
        }
        outIndex = static_cast<std::size_t>(parsed - 1);
        return true;
    } catch (const std::exception&) {
        return false;
    }
}
```

또한 이와 형태가 유사한 "숫자 파싱 + 유효성 검사 + try/catch" 패턴이 아래
3곳에도 각자 다시 구현되어 있다(값 이름/조건만 다름, 사실상 같은 스멜의
변주):

- `src/Controller/SampleManagementController.cpp:15-45`
  (`tryParseDouble`/`tryParseInt`, `std::optional` 반환 버전)
- `src/Controller/OrderIntakeController.cpp:20-32`
  (`tryParsePositiveInt`, out-parameter 버전, "1 이상"만 다름)
- `src/Controller/MainMenuController.cpp:12-24`
  (`tryParseMenuNumber`, out-parameter 버전, 범위 검사 없음)

즉 "`std::stoi` + `consumed` 전체 소비 검사 + try/catch로 예외를 bool로 변환"
이라는 동일한 관용구가 **컨트롤러 5개에 걸쳐 5번** 재발명됐다. 병렬 트랙(A~F)
구조상 각 worktree가 서로의 구현을 보지 못한 채 같은 문제를 각자 해결한
전형적 결과다.

**제안**: 순수 함수이고 콘솔/모델에 대한 의존이 전혀 없으므로, Controller
계층의 공용 유틸 헤더로 추출한다.

```cpp
// src/Controller/MenuInput.h (신규, 순수 함수만 포함, 헤더온리 가능)
namespace Controller {

// 1-기반 목록 번호를 파싱한다. 숫자가 아니거나 [1, listSize] 범위를 벗어나면
// std::nullopt. 성공 시 0-기반 인덱스를 반환한다.
std::optional<std::size_t> tryParseListSelection(const std::string& rawInput, std::size_t listSize);

// 임의 정수를 파싱한다(범위 제한 없음). 실패 시 std::nullopt.
std::optional<int> tryParseInt(const std::string& rawInput);

// minInclusive 이상의 정수만 허용한다(예: 수량 검증에 minInclusive=1).
std::optional<int> tryParseIntAtLeast(const std::string& rawInput, int minInclusive);

}  // namespace Controller
```

`OrderApprovalController::process()`/`ShipmentReleaseController::process()`는
`tryParseSelection(rawInput, size, outIndex)` 호출부를
`if (const auto idx = Controller::tryParseListSelection(rawInput, size))`로,
`OrderIntakeController`의 `tryParsePositiveInt`는
`tryParseIntAtLeast(raw, 1)`로, `SampleManagementController`/
`MainMenuController`의 정수 파싱도 동일 유틸로 교체할 수 있다.

**계층 판단 근거**: Domain(`src/Domain/`)이 아니라 **Controller 공용 유틸**로
둬야 한다 — 이 로직은 "1-기반 사용자 입력 문자열을 목록 인덱스로 바꾼다"는
콘솔 UI 관심사이지 반도체 시료/주문 도메인 규칙이 아니다(재고 판정, 생산량
계산처럼 `docs/features/*.md`에 근거를 둔 업무 규칙이 아님). `docs/SPEC.md`
ADR-002가 "순수 로직(도메인 검증 규칙, 집계 계산 등)"과 외부 의존성을
구분하는 기준과 같은 논리로, 이 파싱 로직은 도메인이 아니라 UI 입력 파싱이므로
Controller 계층에 남기는 것이 계층 책임에 맞다.

**(B) `filterReservedOrders` / `filterConfirmedOrders` — 구조적 동일 중복
(2회, Rule of Three 근접)**

- `src/Controller/OrderApprovalController.cpp:18-26`
- `src/Controller/ShipmentReleaseController.cpp:16-24`

```cpp
// OrderApprovalController.cpp
std::vector<Model::Order> filterReservedOrders(const std::vector<Model::Order>& orders) {
    std::vector<Model::Order> reserved;
    for (const auto& order : orders) {
        if (order.status == Model::OrderStatus::RESERVED) { reserved.push_back(order); }
    }
    return reserved;
}

// ShipmentReleaseController.cpp — 상태 상수만 다르고 본문은 동일
std::vector<Model::Order> filterConfirmedOrders(const std::vector<Model::Order>& orders) {
    std::vector<Model::Order> confirmed;
    for (const auto& order : orders) {
        if (order.status == Model::OrderStatus::CONFIRMED) { confirmed.push_back(order); }
    }
    return confirmed;
}
```

같은 "상태값으로 주문 목록 필터링" 패턴이 `src/Aggregator/ProductionQueue.cpp:12-18`
(`deriveProductionQueue`, `PRODUCING` 필터 + 정렬)에도 한 번 더 나타난다 —
이쪽은 정렬까지 포함하므로 완전 동일 중복은 아니지만 동일한 "상태 필터"
관용구의 세 번째 사례다.

**제안**: 단순 컨테이너 필터이므로 템플릿 헬퍼 하나로 통합할 수 있다.

```cpp
// src/Controller/MenuInput.h 또는 별도 src/Model/OrderFilter.h
namespace Model {  // 또는 Controller — 근거는 아래 참고

std::vector<Order> filterByStatus(const std::vector<Order>& orders, const std::string& status) {
    std::vector<Order> result;
    for (const auto& order : orders) {
        if (order.status == status) { result.push_back(order); }
    }
    return result;
}

}
```

호출부는 `filterByStatus(orders, Model::OrderStatus::RESERVED)` /
`filterByStatus(orders, Model::OrderStatus::CONFIRMED)`로 교체된다.

**계층 판단 근거**: (A)와 달리 이 필터는 "주문 상태"라는 도메인 개념
(`Model::OrderStatus`)에 대한 연산이고, 이미 `src/Aggregator/ProductionQueue.cpp`가
같은 성격의 함수를 **Aggregator 계층**(순수 함수, `Model::Order` 전용)에 둔
선례가 있다. 따라서 Controller 유틸이 아니라 **`Model` 또는 `Aggregator`
계층의 순수 함수**로 두는 것이 기존 관례와 일관된다. 다만 `ProductionQueue`가
"생산 큐 파생 뷰"라는 특정 의미를 가진 이름이라 범용 필터를 그 파일에 얹는
것은 부적절하므로, `src/Model/OrderFilter.h`(또는 `Aggregator/OrderFilter.h`)
같은 새 작은 헤더로 분리하는 편이 낫다 — Sample 관련 필터가 추후 필요해지면
같은 패턴을 재사용할 수 있다.

**(C) `findSampleName` — 완전 동일 중복 (2회, Rule of Three 근접)**

- `src/View/OrderApprovalView.cpp:15-22`
- `src/View/ShipmentReleaseView.cpp:15-22`

```cpp
// 두 View.cpp에 각각 그대로 존재
std::string findSampleName(const std::vector<Model::Sample>& samples, const std::string& sampleId) {
    for (const auto& sample : samples) {
        if (sample.id == sampleId) { return sample.name; }
    }
    return "(알 수 없는 시료)";
}
```

**제안**: View 계층 공용 헤더(예: `src/View/SampleLookup.h`)로 추출하거나,
Model 계층에 `Model::findSampleName(samples, sampleId)` 순수 함수로 옮긴다.
호출부가 모두 View라는 점, 그리고 "찾지 못하면 표시용 대체 문자열
`(알 수 없는 시료)`을 반환"하는 동작 자체가 화면 표시 관심사이므로, Domain이
아니라 **View 계층 공용 유틸**로 두는 것이 더 적절하다(Model이 "알 수 없는
시료"라는 UI 문구를 알 필요는 없다).

### 2.2 Long Method

- `src/Controller/OrderApprovalController.cpp:58-115`(`process()`, 약 57줄)는
  목록 조회 → 선택 → 재고 확인 표시 → 승인/거절 프롬프트 반복 → 판정 적용 →
  결과 표시까지 하나의 함수가 담당한다. 여러 단계가 순차적으로 나열되어 있어
  가독성은 유지되지만, "재고 확인 표시" 블록(83-91행)과 "승인/거절 프롬프트
  루프" 블록(93-97행)은 각각 `showStockCheck(...)`/`resolveDecision(...)`
  같은 private 메서드로 추출할 여지가 있다. 지금 당장 문제라기보다 "다음에
  이 메서드에 단계가 하나 더 추가되면" 추출을 고려할 대상.
- `src/Controller/SampleManagementController.cpp:102-145`
  (`handleRegister()`, 약 44줄): 위 1.1절 참고. 5단계 입력 검증이 순차 나열.

### 2.3 Data Clumps / Long Parameter List

- `OrderRepository&`와 `SampleRepository&` 두 참조가 항상 함께 생성자
  파라미터로 전달되는 패턴이 **4개 Controller**에서 반복된다:
  `OrderApprovalController`(`src/Controller/OrderApprovalController.h:24-25`),
  `ShipmentReleaseController`(`src/Controller/ShipmentReleaseController.h:25-26`),
  `ProductionLineController`(`src/Controller/ProductionLineController.h:21-22`),
  `MonitoringController`(`src/Controller/MonitoringController.h:17-18`).
  전형적인 Data Clumps다 — 두 값이 항상 같이 몰려다닌다는 것은 개념적으로
  하나의 단위("주문 처리에 필요한 저장소 묶음")일 가능성을 시사한다.
  다만 각 Controller가 그 외에도 View/`nowProvider`를 서로 다르게 요구하고,
  생성자 파라미터 개수 자체는 3~4개로 아직 "Long Parameter List"라고 부를
  정도는 아니다(교안 기준 통상 4개 초과부터 경계). **지금 당장 `Repositories`
  구조체로 묶는 리팩토링을 강행하면 오히려 매개변수 객체 하나 늘리는 것 대비
  이득이 크지 않다** — 5번째 Controller가 같은 조합을 필요로 하는 시점(이미
  4번째라 임계에 근접)에 `struct OrderRepositories { OrderRepository&
  orderRepository; SampleRepository& sampleRepository; };` 같은 Parameter
  Object 도입을 권장한다(우선순위 절 참고).

### 2.4 Primitive Obsession

- `Model::Order::status`(`src/Model/Order.h:15`)가 `std::string`이고, 유효
  값 집합은 `Model::OrderStatus`(`src/Model/OrderStatus.h`)의 문자열 상수
  5개로만 별도 관리된다. 이는 전형적인 Primitive Obsession 패턴에 해당하지만,
  1.2절(OCP)에서 설명한 대로 **의도적 결정**(Mission1 이식 코드와의 하위 호환)
  이므로 지금 되돌리는 것은 권장하지 않는다.

### 2.5 Message Chains / Middle Man

- 뚜렷한 Message Chains(`a.getB().getC().getD()` 형태의 연쇄 호출)는 발견되지
  않았다. Repository 계층(`SampleRepository`가 `JsonFileRepository`를 감싸는
  구조, `src/Repository/SampleRepository.h:29`)은 얼핏 Middle Man처럼 보일 수
  있으나, 실제로는 `JsonValue`(범용 JSON) ↔ `Model::Sample`(타입 있는 도메인
  구조체) 변환(`SampleJson.h/.cpp`)이라는 실질적 책임을 수행하므로 단순
  위임(Middle Man 스멜)이 아니다 — 위반 없음.

### 2.6 Divergent Change / Shotgun Surgery

- **Shotgun Surgery 소지**: 1.2절에서 다룬 주문 상태 문자열 비교가 5곳에
  흩어져 있는 것 자체가 "상태값이 하나 바뀌면 5개 파일을 고쳐야 하는" 전형적
  Shotgun Surgery 패턴이다. 다만 현재는 상태 집합이 안정적(`docs/PLAN.md`
  Phase 1에서 freeze 선언)이라 실제 변경 압력이 없다 — 우선순위 낮음(2.7 참고).
- **Divergent Change**: 발견되지 않았다. 각 Controller는 자신의 메뉴 하나의
  변경 사유만 가지고 있다(승인/거절 화면 문구가 바뀌어도 출고 Controller는
  영향받지 않음).

### 2.7 Speculative Generality

- `ICrudRepository`/`JsonFileRepository`(`src/Repository/`)는 범용 CRUD
  인터페이스이지만 실제로 `SampleRepository`/`OrderRepository` 두 곳에서만
  쓰인다. 다만 이는 Mission1/DataPersistence PoC에서 이미 검증된 재사용
  자산을 그대로 가져온 것이고(`docs/PLAN.md` Phase 0), 실제로 idField만
  다르게 주입해 두 번 재사용되고 있으므로 과설계로 보기 어렵다 — 위반 없음.

---

## 3. 우선순위

### 지금 당장 고칠 가치가 있는 것 (이미 Rule of Three 충족/근접)

| 항목 | 근거 파일:줄 | 중복 횟수 |
|---|---|---|
| `tryParseSelection`/유사 정수 파싱 관용구 통합 → `Controller/MenuInput.h` | `OrderApprovalController.cpp:29-41`, `ShipmentReleaseController.cpp:27-39`, `SampleManagementController.cpp:15-45`, `OrderIntakeController.cpp:20-32`, `MainMenuController.cpp:12-24` | 5회 (완전 동일 2회 + 변형 3회) |
| `filterReservedOrders`/`filterConfirmedOrders` 통합 → `filterByStatus` | `OrderApprovalController.cpp:18-26`, `ShipmentReleaseController.cpp:16-24` (+ `ProductionQueue.cpp:12-18` 유사) | 2회 완전 동일 + 유사 1회 |
| `findSampleName` 통합 → `View` 공용 유틸 | `OrderApprovalView.cpp:15-22`, `ShipmentReleaseView.cpp:15-22` | 2회 완전 동일 |

세 항목 모두 (1) 완전히 동일하거나 사실상 동일한 코드가 (2) 이미 2회 이상
발견되었고(첫 번째 항목은 5회로 Rule of Three를 명백히 초과), (3) 추출
비용이 낮은(순수 함수, 부작용 없음, 테스트로 그대로 검증 가능) 리팩토링이라
지금 처리하는 것이 안전하고 이득이 크다. 다만 각 Controller/View가 이미
GoogleTest로 커버되어 있으므로(`docs/PLAN.md` Phase 4/6 완료 기록), 추출 시
반드시 기존 테스트가 그대로 통과하는지 회귀 확인이 필요하다(TDD 원칙상
추출 자체도 "테스트가 있는 상태에서의 리팩토링"이므로 새 Red 테스트 없이
진행 가능 — 다만 `CLAUDE.md` 2절의 Red-Green-Refactor 강제 원칙과 상충하지
않도록, 추출한 새 유틸 함수 자체에 대한 단위 테스트를 별도로 추가하는 것을
권장한다).

### 나중에 유사 패턴이 한 번 더 나오면 고려할 것

| 항목 | 근거 | 판단 |
|---|---|---|
| `Order::status`를 `std::string` → `enum class`로 승격 | `Model/OrderStatus.h:14-18`, 5곳 문자열 비교 | 상태 종류가 실제로 늘어나는 다음 요구사항이 나올 때. 지금은 Mission1 이식 코드와의 하위 호환이 더 큰 가치 |
| `OrderRepository&`+`SampleRepository&` Data Clumps를 `Repositories` 구조체로 묶기 | 4개 Controller 생성자(`OrderApprovalController.h`/`ShipmentReleaseController.h`/`ProductionLineController.h`/`MonitoringController.h`) | 이미 4회로 임계 근접. 5번째 Controller가 같은 조합을 요구하면 즉시 추출 권장 |
| `SampleRepository`/`OrderRepository`를 위한 `ISampleRepository`/`IOrderRepository` 추상화 (DIP 강화) | 1.5절 | 두 번째 저장 구현체(DB 등)가 실제로 필요해질 때까지 보류 — 지금은 Speculative Generality 위험이 더 큼 |
| `OrderApprovalController::process()` Long Method 분해 | `OrderApprovalController.cpp:58-115` | 이 메서드에 단계가 하나 더 추가되는 시점 |

---

## 4. 결론 요약

SOLID 5원칙 중 **LSP·ISP는 위반 사례 없음**, **SRP는 사실상 위반 없음**(경미한
Long Method 관찰만 존재), **OCP·DIP는 부분적 위반 소지**가 있으나 둘 다
Mission1 이식 코드와의 하위 호환/현재 규모 대비 과설계 회피라는 의도적
트레이드오프로 문서(`docs/PLAN.md`)에 근거가 남아 있어 즉시 교정이
필요하지는 않다(다음 요구사항 변경 시점까지 보류 권장).

코드 스멜 관점에서는 병렬 트랙 구조가 예상대로 **중복 함수 3종**
(`tryParseSelection` 계열 5회, `filterReservedOrders`/`filterConfirmedOrders`
2회+유사 1회, `findSampleName` 2회)을 낳았음을 확인했다. 이 중 파싱 유틸은
Rule of Three를 명백히 초과(5회)해 최우선 추출 대상이며, 나머지 두 건도
2회 완전 동일 중복으로 지금 추출하는 것이 합리적이다. 계층 배치는 파싱/필터/
조회 성격에 따라 각각 Controller 공용 유틸(`src/Controller/MenuInput.h`),
Model/Aggregator 순수 함수, View 공용 유틸로 나누어 제안했다 — 세 경우 모두
Domain(`src/Domain/`)에 넣지 않은 이유는 이 로직들이 "반도체 시료/주문
업무 규칙"이 아니라 UI 입력 해석·목록 필터링·화면 표시 보조라는 성격을
가지기 때문이다.
