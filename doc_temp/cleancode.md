# SampleOrderSystem Clean Code 리뷰

## 개요

> **갱신(Phase 8 완료 시점)**: 이 문서는 Phase 8(메인 메뉴 통합) 작업 *도중*
> 작성됐다. 8-1절이 지적한 "메인 메뉴 미배선" 문제는 이후 같은 Phase 8에서
> 해소됐다 — 아래 8-1절과 "우선순위별 개선 권장" 1번에 갱신 표시를 남긴다.
> 발견된 나머지 항목(특히 `stoi` 파싱 5중 중복)은 `docs/PLAN.md` Phase 9로
> 이관해 별도 처리한다.

- **검토 대상**: `src/` 전체 (Model, Repository(Json 포함), Aggregator, Domain, Controller, View, `main.cpp`) — 총 70개 파일 전수 확인.
- **검토 기준**: `C:\sm4721.lee\CleanCode교안_요약.md` 중 "1일차 — 클린코드 개요 & 1부"와 "2일차 — 객체지향, 캡슐화, 예측성"(Naming Rule / 함수 원칙 / Explicit Code·Magic Number / bool 규칙 / 주석 / Formatting / 객체지향(모듈화·결합도·응집도·안전한 모듈·상속) / Smart Pointer·DI / 캡슐화 / 예측성·Side Effect). 3일차 이후 리팩토링·TDD 카타 내용은 범위에서 제외했다.
- **`docs/conventions/coding-convention.md`와 중복되는 지적은 최소화**했다 — 이 저장소는 이미 K&R 중괄호, 4-space 들여쓰기, `#pragma once`, `static_cast`, `nullptr`, DI(참조/스마트포인터), `std::optional` 등 컨벤션 대부분을 잘 지키고 있으므로 해당 항목은 "특히 잘된 점"에서 짧게만 언급하고, 아래 카테고리별 절에서는 실제 개선 여지가 있는 지점 위주로 다룬다.

---

## 1. Naming Rule

### 1-1. Repository/Json 계층의 메서드 네이밍이 나머지 코드베이스와 불일치
`docs/conventions/coding-convention.md` 1.1절은 메서드/함수를 `camelCase`로 규정하고, 실제로 `Repository::SampleRepository`(`findAll`, `findById`, `create`), `Aggregator`, `Domain`, `Controller`, `View` 전체가 이를 지킨다. 그런데 Mission1에서 이식된 아래 파일들만 `PascalCase` 메서드명을 그대로 쓴다.

- `src/Repository/ICrudRepository.h:19-31` — `Create`, `ReadAll`, `ReadById`, `Update`, `Delete`
- `src/Repository/JsonFileRepository.h:20-29` — 동일 + `Load`, `Save`, `GenerateNextId`
- `src/Repository/Json/JsonValue.h:47-76` — `GetType`, `IsNull`, `AsBoolean`, `MakeArray` 등
- `src/Repository/Json/JsonParser.h:22-42`, `src/Repository/Json/JsonWriter.h:22-29`

→ 같은 저장소 안에서 "메서드는 camelCase"라는 하나의 규칙에 대해 두 가지 표기가 공존한다. `SampleRepository::create()`가 내부적으로 `repository_->Create()`를 호출하는 코드(`SampleRepository.cpp:35`)를 읽을 때 순간적으로 대소문자 규칙이 바뀌어 읽는 흐름이 끊긴다. Mission1 이식 코드를 그대로 가져온 것이라 우선순위는 낮지만, 최소한 신규 코드에서는 이 경계를 명확히 인지하고 있어야 한다.

### 1-2. `Model::OrderStatus`로 상수화해 놓고 Aggregator에서는 매직 문자열을 다시 쓴다
`Model/OrderStatus.h`는 `RESERVED`/`REJECTED`/`PRODUCING`/`CONFIRMED`/`RELEASED` 5개 상수를 정의해 "값 집합을 한 곳에 고정(freeze)"하겠다고 명시한다(`OrderStatus.h:8-11`). 대부분의 Controller/Aggregator는 이를 사용하지만(`ProductionQueue.cpp:15`, `MonitoringController.cpp` 등), 아래 두 곳은 정의된 상수를 쓰지 않고 리터럴 문자열을 재입력하고 있다.

```cpp
// src/Aggregator/OrderStatusSummary.cpp:10-17
if (order.status == "RESERVED") {
    ++summary.reservedCount;
} else if (order.status == "CONFIRMED") {
```

```cpp
// src/Aggregator/StockStatus.cpp:11-13
bool isPendingDemandStatus(const std::string& status) {
    return status == "RESERVED" || status == "CONFIRMED" || status == "PRODUCING";
}
```

→ `Model::OrderStatus::RESERVED` 같은 상수를 정의한 이유 자체가 "문자열 오타/불일치를 컴파일 타임에 방지"하는 것인데, 이 두 파일은 그 안전장치를 우회한다. 상수 값이 나중에 바뀌면(예: "RESERVED" → "RESERVED_ORDER") 이 두 파일만 조용히 깨진다. `Model::OrderStatus::RESERVED` 등으로 교체 권장.

### 1-3. "Info" 같은 만능 접미사
`Domain/ProductionProgressRecalculator.h:15` `struct ProgressInfo`는 실제로는 "아직 생산 중인 주문 1건의 진행률/완료 예상 시각"을 나타내는데 `Info`라는 의미 없는 접미사를 쓴다. `ProductionProgress`나 `QueueProgress` 등으로 바꾸면 이름만으로 내용이 더 드러난다. (`JsonValue`의 "Value"는 JSON 스펙 자체의 용어라 예외로 둘 만하다.)

---

## 2. 함수 원칙 (작게 / 한 가지만 / 인수 최소화 / 추상화 레벨 통일)

### 2-1. `stoi` 파싱-검증 로직이 5개 파일에 거의 동일하게 중복
"문자열 전체가 정수로 소비되는지" 확인하는 동일한 패턴이 서로 다른 Controller 5곳에 복붙되어 있다.

- `src/Controller/MainMenuController.cpp:12-24` (`tryParseMenuNumber`)
- `src/Controller/SampleManagementController.cpp:31-45` (`tryParseInt`)
- `src/Controller/OrderIntakeController.cpp:20-32` (`tryParsePositiveInt`)
- `src/Controller/OrderApprovalController.cpp:29-41` (`tryParseSelection`)
- `src/Controller/ShipmentReleaseController.cpp:27-39` (`tryParseSelection`)

핵심부(`std::stoi(raw, &consumed); if (consumed != raw.size()) ...`)는 5곳 모두 동일하다. 게다가 반환 스타일도 두 갈래로 갈린다: `SampleManagementController`는 `std::optional<int>` 반환(2-2 참고), 나머지 4곳은 `bool` 반환 + `outValue`/`outIndex` 출력 파라미터. 같은 목적의 함수가 파일마다 시그니처가 다르면, 한 파일의 파싱 규칙을 고치고 나머지 4곳은 안 고치는 사고가 나기 쉽다. `Domain` 또는 공용 유틸(예: `Controller/InputParsing.h`)로 추출해 하나로 합치는 것을 권장한다.

### 2-2. 같은 종류 함수인데 반환 스타일이 파일마다 다르다 (예측성과도 연결)
- `SampleManagementController.cpp:15-45`: `tryParseDouble`/`tryParseInt`는 `std::optional<T>`를 반환 — 교안의 "출력은 return"에 부합.
- `OrderIntakeController.cpp:20-32`, `OrderApprovalController.cpp:29-41`, `ShipmentReleaseController.cpp:27-39`, `MainMenuController.cpp:12-24`: `bool` + `int& outValue`로 출력 — 출력 파라미터에 `out` 접두어를 붙인 점은 교안 규칙을 따랐지만, 같은 문제(파싱 성공 여부 + 값)를 어떤 파일은 `optional` 리턴으로, 어떤 파일은 out-파라미터로 풀어 스타일이 갈린다. 하나로 통일 권장(가급적 `std::optional<int>` 리턴 쪽).

### 2-3. `OrderApprovalController::process()`가 여러 추상화 레벨을 한 함수에 섞는다
`src/Controller/OrderApprovalController.cpp:58-115` (약 57줄)는 다음을 한 함수에서 순서대로 처리한다: (1) 목록 조회/필터링, (2) 화면 표시, (3) 번호 파싱/검증, (4) 재고 계산 및 안내 문구 분기, (5) Y/N 재입력 루프, (6) 판정 적용, (7) 저장, (8) 결과 문구 분기. 특히 84-91행(재고 충분/부족 분기 + `Domain::calculateProductionPlan` 호출)과 93-97행(입력 재요청 루프)은 서로 다른 추상화 레벨(도메인 계산 vs 입력 루프)이 한 화면에 뒤섞여 있어, 함수 하나를 읽으며 코드 레벨을 계속 오르내려야 한다. `resolveSelectedOrder()`, `reportStockStatus()`, `promptValidDecision()` 정도로 추출하면 `process()`는 8줄 내외의 "목차"처럼 읽힐 수 있다. `ShipmentReleaseController::process()`(같은 파일, 48-71행)도 같은 패턴이지만 판정이 단순해 상대적으로 덜 심각하다.

### 2-4. 긴 매개변수 리스트
`src/View/OrderApprovalView.h:43-44`:
```cpp
void showInsufficientStock(const std::string& sampleName, int stockQty, int quantity, int shortageQty,
    int actualProductionQty, double totalProductionTimeMin);
```
인수 6개(문자열 1 + 숫자 5). 교안의 "인수는 최소화, 인수 객체화" 권고에 따라 `StockShortageDisplay` 같은 값 객체로 묶으면 호출부(`OrderApprovalController.cpp:89-90`, 이미 121자를 넘는 줄)도 짧아지고 인수 순서를 착각할 위험도 줄어든다.

### 2-5. (경미) `SampleManagementController::handleRegister()`의 반복 구조
`src/Controller/SampleManagementController.cpp:102-145`는 "입력 받기 → `tryParseX` → 실패 시 안내 후 `return`"이 4번 거의 같은 모양으로 반복된다. 각 검증의 의미가 달라 억지로 합칠 필요는 없지만, 필드 수가 늘어나면 이 반복이 비례해서 늘어나는 구조라는 점은 인지해 둘 만하다.

---

## 3. Explicit Code / Magic Number

### 3-1. 표 정렬 방식이 View마다 다르다 — 잠재적 정렬 깨짐
`SampleManagementView.cpp:76-81`은 `std::left`/`std::setw`로 열 너비를 명시적으로 고정하는데, `OrderApprovalView.cpp:36-37`과 `ShipmentReleaseView.cpp:35-37`은 동일한 "번호/주문번호/고객/시료/수량" 표를 문자열 리터럴 공백(`"   "`)으로 흉내만 낸다.
```cpp
// src/View/OrderApprovalView.cpp:36-37
line << "[" << index << "]   " << order.orderId << "   " << order.customerName << "   "
     << findSampleName(samples, order.sampleId) << "   " << order.quantity << " ea   " << order.status << "\n";
```
고객명/시료명 길이가 조금만 길어져도(한글 2~3자 차이) 열이 어긋난다. `std::setw` 기반 방식으로 통일 권장.

### 3-2. 날짜 문자열 슬라이싱의 매직 인덱스
`src/Controller/OrderIntakeController.cpp:92`:
```cpp
const std::string datePart = nowIso8601.substr(0, 4) + nowIso8601.substr(5, 2) + nowIso8601.substr(8, 2);
```
바로 위 주석(90-91행)이 "YYYY-MM-DDTHH:MM:SS" 포맷임을 설명해 주긴 하지만, `0,4`/`5,2`/`8,2`라는 숫자 자체는 여전히 매직이다. `kYearLen=4`, `kMonthOffset=5` 같은 이름 있는 상수 또는 `Domain::TimeUtil`에 "YYYYMMDD 추출" 함수를 하나 추가하는 편이 이 값들이 어디서 왔는지(ISO8601의 필드 폭)를 코드 자체로 드러낸다.

### 3-3. (참고) 캐스팅은 전반적으로 명시적
`static_cast<int>`, `static_cast<std::size_t>`, `static_cast<unsigned char>`(`OrderApprovalController.cpp:44,48`) 등 C 스타일 캐스트 없이 전부 명시적으로 처리되어 있다 — 이 항목은 위반 없음.

---

## 4. bool 규칙

- 부정형 변수/함수명(`isNotValid`류)이나 다중 부정은 전 코드베이스에서 발견되지 않았다. `isYes`, `isApproveChoice`, `isRejectChoice`, `hasRequiredData`, `hasPreviousCompletion`, `hasValue()` 등 전부 긍정형으로 일관되게 명명되어 있다 — **위반 없음, 잘 지켜지고 있다.**
- 다만 4-1에서 지적한 대로 "성공 여부를 bool로 반환 + out 파라미터"와 "std::optional 반환" 두 스타일이 혼재하는 점은 bool 규칙 자체의 문제라기보다 2-2의 예측성 이슈로 다시 연결된다.

---

## 5. 주석

### 5-1. "Phase N" 이력성 주석이 코드 전반에 퍼져 있다
`docs/PLAN.md`의 작업 단계(Phase 0~8)를 가리키는 주석이 20곳 넘게 있다. 예:
- `src/Controller/MainMenuController.h:8-11` "Phase 0에서는 6개 업무 메뉴 모두 '아직 구현되지 않았습니다' 스텁으로만 연결하고, 실제 동작은 Phase 2~7에서 각 메뉴별로 채운다."
- `src/main.cpp:12-13` "Phase 0에서는 Model/Repository를 아직 배선하지 않는다 — 실제 업무 메뉴 연결은 Phase 2~7에서 이뤄진다."
- `src/View/ProductionLineView.h:23` "Phase 5: PRODUCING 큐...를 콘솔에 표시한다."

이런 주석은 "지금 이 코드가 왜 이런 모양인가"를 프로젝트 진행 단계에 결부시켜 설명하는데, 실제로 Phase 2~7에 해당하는 기능(주문 접수/승인/생산/출고/모니터링 컨트롤러)은 이미 전부 구현되어 있다(6절 참고). 즉 `MainMenuController.h`/`main.cpp`의 이 주석들은 이미 사실과 다른 상태다 — 교안이 경고하는 "유지보수되지 않는 주석"의 전형적인 예다. Phase 배선이 끝나는 시점에 이런 주석은 전부 제거하거나 최신화해야 한다.

### 5-2. 그 외 주석 품질은 양호
대부분의 주석은 "왜"(Precondition, 계층 책임 분리 이유, 순수 함수인 이유, ADR 참조)를 설명하고 있어 `docs/conventions/coding-convention.md` 7절("WHY를 설명하는 주석만 작성")을 잘 따른다. 죽은 코드/이력(커밋 로그성) 주석은 5-1의 Phase 주석을 빼면 발견되지 않았다.

---

## 6. Formatting

### 6-1. 120자 초과 라인
교안은 가로 스크롤 방지를 위해 대략 120자 내외를 권장한다. 아래 10개 파일에서 121자 이상 라인이 발견된다: `Controller/MonitoringController.h`, `Controller/MonitoringController.cpp`, `View/ShipmentReleaseView.cpp`, `Controller/ShipmentReleaseController.h`, `Controller/ShipmentReleaseController.cpp`, `Domain/ProductionProgressRecalculator.cpp`, `Controller/ProductionLineController.h`, `Controller/OrderApprovalController.cpp`, `Controller/OrderApprovalController.h`, `View/OrderApprovalView.cpp`. 예:
```cpp
// src/Controller/OrderApprovalController.cpp:88 (127자)
Domain::calculateProductionPlan(selectedOrder.quantity, sample.stockQty, sample.yield, sample.avgProductionTimeMin);
// src/View/OrderApprovalView.cpp:29 (128자)
void OrderApprovalView::showReservedOrders(const std::vector<Model::Order>& orders, const std::vector<Model::Sample>& samples) {
```
대부분 긴 매개변수 목록이 한 줄에 몰려서 생긴 결과라, 4-4의 "인수 객체화"를 적용하면 자연히 완화되는 경우가 많다.

### 6-2. 클래스/파일 크기, 메서드명은 전반적으로 양호
가장 큰 `.cpp`도 165줄(`SampleManagementController.cpp`) 수준으로 과대 클래스는 없다. 메서드명도 `showX`/`promptX`/`handleX`/`decideX` 등 "기사 제목처럼" 일관된 동사 접두어 규칙을 따른다 — 위반 없음.

---

## 7. 객체지향 (결합도/응집도/캡슐화/안전한 모듈)

### 7-1. `JsonFileRepository::ReadById`가 내부 컨테이너로의 원시 포인터를 반환한다 (댕글링 위험)
```cpp
// src/Repository/JsonFileRepository.cpp:102-112
const JsonValue* JsonFileRepository::ReadById(const string& id) const {
    for (const JsonValue& entry : records_.AsArray()) {
        if (...) return &entry;
    }
    return nullptr;
}
```
`records_`는 내부적으로 `vector<JsonValue>`(`JsonValue::ArrayType`)다. `Create()`가 이 벡터에 `push_back`하면 재할당이 일어날 수 있고, 그 순간 이전에 `ReadById`/`ReadAll`이 돌려준 포인터·참조는 모두 무효화된다. 현재 `SampleRepository::findById`(`SampleRepository.cpp:26-32`)는 반환 즉시 `Model::Sample`로 복사해 버려서 실제 버그로 이어지진 않지만, 이는 "호출부가 우연히 안전하게 쓰고 있을 뿐" 인터페이스 자체가 안전성을 보장하지 않는 상태다. 교안의 "안전한 모듈 = private + Precondition Check로 불필요 접근 차단" 원칙에 비추면, `ReadById`가 포인터 대신 값(`optional<JsonValue>`) 또는 인덱스를 반환하게 바꾸는 편이 더 안전하다.

### 7-2. Model 구조체는 순수 데이터 + public 필드 — 검증은 오직 Controller 경계에서만
`Model::Sample`(`Sample.h:10-16`), `Model::Order`(`Order.h:10-26`) 모두 필드가 전부 `public`이고 setter/불변식 검사가 없다. 예를 들어 `yield`가 `[0.0, 1.0]` 범위여야 한다는 규칙은 `SampleManagementController::handleRegister()`(`SampleManagementController.cpp:119-123`)에서만 검사되고, `Model::Sample`을 직접 생성하는 다른 코드 경로(예: 향후 추가될 Import 기능, 테스트 코드)는 이 규칙을 우회할 수 있다. 이는 `docs/SPEC.md` ADR상 의도된 설계(Model=순수 데이터, Repository=영속화만)이므로 지금 당장 문제는 아니지만, 교안의 "Setter 내부 유효성 검사(방어적 프로그래밍)" 관점에서는 "이 구조체를 만드는 진입점이 하나뿐"이라는 전제가 앞으로도 유지되는지 주기적으로 재확인이 필요한 지점이다.

### 7-3. 결합도/응집도 자체는 양호
Controller는 전부 `Repository`/`View`를 생성자 참조 주입으로 받고(`= delete` 복사 금지 포함), 도메인 판정(`OrderApprovalDecision`, `ShipmentReleaseDecision`, `Domain::*`)과 오케스트레이션(`*Controller`)이 파일 단위로 분리되어 있다. 계층 간 책임(Model/Repository/Domain/Aggregator/Controller/View)이 파일 상단 주석에 명시적으로 기록되어 있고 실제 코드도 대체로 이를 지킨다 — Loose Coupling/단일 책임 원칙이 전반적으로 잘 적용된 부분이다.

---

## 8. 예측성 / Side Effect

### 8-1. ~~(가장 중요) 메인 메뉴가 실제로 존재하는 기능을 "미구현"으로 안내한다~~ → **해소됨(Phase 8 완료)**
`src/Controller/MainMenuController.cpp:39-56`은 6개 메뉴 전부를 `view_.showNotImplemented(...)`로 스텁 처리한다. 그런데 `SampleManagementController`, `OrderIntakeController`, `OrderApprovalController`, `ProductionLineController`, `ShipmentReleaseController`, `MonitoringController`는 이미 각각 완성되어 있고(1~7절에서 검토한 그 코드들), `main.cpp:14-18`도 여전히 `MainMenuController`만 조립하고 나머지 Controller는 배선하지 않는다.

→ 사용자가 콘솔에서 "[1] 시료 관리"를 선택하면 실제로 동작하는 기능이 있음에도 "아직 구현되지 않았습니다"를 본다. 이는 교안의 "최소 놀람의 원칙"(시스템 동작이 사용자의 일반적 기대를 벗어나지 않아야 한다)을 정면으로 위반하는 사례다. Phase 8(메인 메뉴 배선)이 아직 완료되지 않았다는 프로젝트 진행 상황의 문제이긴 하지만, 코드 리뷰 관점에서는 "완성된 기능이 죽은 진입점 뒤에 숨어 있다"는 점 자체가 예측성 문제로 기록해 둘 만하다.

**해소 내역**: `MainMenuController`가 6개 Controller/View를 내부적으로 소유·조립하도록
재구성되어, 이제 각 메뉴 번호가 해당 기능을 실제로 호출한다(`run()`/`process()`).
`showNotImplemented`/`ShowNotImplemented` 스텁과 그 테스트는 더 이상 쓰이지 않아
제거했다. `SampleOrderSystem.exe`를 직접 실행해 등록→접수→승인→생산→출고→모니터링
전체 시나리오가 실제로 동작함을 확인했다(`docs/PLAN.md` Phase 8 verify 기록 참고).

### 8-2. 순수 함수 경계는 잘 지켜지고 있다
`Domain::calculateProductionPlan`, `Domain::recalculateProductionProgress`, `Domain::toIso8601`/`parseIso8601`, `Aggregator::*`, `Controller::decideApproval`/`decideRejection`/`decideRelease` 전부 시스템 시계·콘솔·파일 I/O를 직접 호출하지 않고 "현재 시각"을 파라미터로 주입받는다. `now`를 실제로 읽는 지점은 `ProductionLineController::run()`(`ProductionLineController.cpp:58`)과 각 Controller의 `nowProvider_` 호출 지점뿐으로 한정되어 있어, "이름은 조회 함수처럼 보이지만 내부에 숨은 부수효과가 있는" 유형의 문제(Side Effect 은닉)는 발견되지 않았다.

### 8-3. Input/Output 파라미터 규칙 준수는 혼재 (2-2/4절과 연결)
입력은 대부분 `const &`로 잘 받는다. 출력은 앞서 지적한 대로 `optional` 반환과 `bool + out파라미터`가 혼재하며, `out` 접두어 자체는 일관되게 지켜지고 있다(`outIndex`, `outValue`) — 이 부분은 준수, 리턴 스타일 통일만 남은 문제다.

---

## 특히 잘된 점 (짧게)

- `docs/conventions/coding-convention.md`가 요구하는 항목(K&R 중괄호, 4-space, `#pragma once`, `static_cast`/`nullptr`, 접근 지정자 순서, 파일 include 순서 주석 `// 1. 표준 라이브러리` 등)은 검토한 모든 신규 코드에서 예외 없이 지켜지고 있다.
- bool 네이밍(긍정형), `out` 접두어 출력 파라미터, DI(생성자 참조 주입 + 복사 금지) 전부 교안 규칙을 잘 따른다.
- 도메인 판정(승인/거절/출고/생산량 계산)이 순수 함수로 철저히 분리되어 있고, 시스템 시계·콘솔 I/O 호출 지점이 Controller 계층으로 명확히 국한되어 있다 — 예측성/테스트 용이성이 높다.
- 클래스/파일 크기가 전반적으로 작고, 계층별 책임이 파일 최상단 주석에 always 명시되어 있어 코드 자체가 "왜 이렇게 나뉘었는지" 설명한다.

---

## 우선순위별 개선 권장

### 중요 (기능/안전성에 영향)
1. ~~**메인 메뉴 배선 완료**~~ → **완료(Phase 8)** — `MainMenuController`/`main.cpp`가 이미 완성된 6개 Controller를 실제로 호출하도록 연결. 최소 놀람 원칙 위반 해소(8-1).
2. ~~**`stoi` 파싱 로직 5중 중복 제거**~~ → **완료(Phase 9)** — `Controller::MenuInput`(`tryParseInt`/`tryParseIntAtLeast`/`tryParseListSelection`)으로 통합, 반환 스타일도 `std::optional` 리턴으로 통일(2-1, 2-2 해소). `docs/PLAN.md` Phase 9 완료 기록 참고.
3. **Aggregator의 매직 문자열을 `Model::OrderStatus::*` 상수로 교체** — `OrderStatusSummary.cpp:10-17`, `StockStatus.cpp:11-13`(1-2).
4. **`JsonFileRepository::ReadById`의 댕글링 포인터 위험 제거** — 값 반환 또는 `optional`로 변경(7-1).

### 사소함 (가독성/일관성)
5. ~~`OrderApprovalController::process()` 등 여러 단계가 섞인 함수 추출·분리~~ → **완료** — `reportStockStatus()`/`resolveApprovalDecision()` 두 private 메서드로 분리, `process()`가 57줄 → 약 24줄로 축소(2-3).
6. ~~`showInsufficientStock` 등 긴 매개변수 목록을 값 객체로 묶기~~ → **완료** — `View::InsufficientStockDisplay` 값 객체(6개 필드) 도입, 호출부 인수 순서 착각 위험 및 120자 초과 라인 함께 완화(2-4, 6-1).
7. View 표 정렬 방식을 `std::setw` 기반으로 통일(3-1).
8. Repository/Json 계층의 `PascalCase` 메서드명과 나머지 코드의 `camelCase` 불일치 인지(1-1, Mission1 이식분이라 낮은 우선순위).
9. `Phase N` 이력성 주석 정리 — 특히 이미 사실과 달라진 `MainMenuController.h`/`main.cpp`의 주석부터(5-1).
10. `ProgressInfo` 등 `Info` 접미사 이름 다듬기(1-3), 날짜 슬라이싱 매직 인덱스에 이름 붙이기(3-2).
11. ~~UTF-8 BOM 누락(신규 `.cpp` 파일 전반)~~ → **완료** — 이 문서 자체에는 별도 번호로 없었지만 매 Phase 검증(code-reviewer/spec-check)에서 반복 지적됐던 항목. `src/`, `tests/` 하위 `.h`/`.cpp` 113개 파일 전부에 UTF-8 BOM을 부착해 `.editorconfig`/`docs/SPEC.md` ADR-006과 실제 파일 상태를 일치시켰다(재빌드/전체 회귀 245/245 PASS로 인코딩 문제 없음 확인).
