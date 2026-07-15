# PLAN — SampleOrderSystem

각 Phase 완료 시 커밋 메시지 초안을 제시하고, 사용자 승인 후에만 커밋한다
(`../CLAUDE.md` 3절). Phase 순서는 Mission1 4개 PoC의 "Phase 0~3" 프레임을 그대로
따르지 않고, **PoC 통합 → 실제 업무 플로우** 순서로 재구성한다.

**TDD 필수** (`../CLAUDE.md` 2절): Mission1 PoC 4개와 달리 이 저장소는 모든 Phase에서
Red(실패하는 테스트)→Green(최소 구현)→Refactor 순서를 강제한다. 아래 각 Phase의
"구현" 항목은 전부 "테스트를 먼저 작성한 뒤 구현"하는 것을 전제로 한다.

## Phase 0 — 프로젝트 초기 설정 + Mission1 PoC 통합

**목표**: Visual Studio 솔루션/프로젝트를 만들고, Mission1에서 이미 검증된 4개
PoC(`Mission1/ConsoleMVC`, `Mission1/DataPersistence`, `Mission1/DataMonitor`,
`Mission1/DummyDataGenerator`)의 산출물을 이 저장소로 가져와 통합한다. 이 Phase가
이번 계획의 핵심 차별점이다 — Mission1 각 저장소의 Phase 0(신규 셋업)과 달리, 여기서는
"이미 검증된 설계를 옮겨와 하나의 시스템으로 엮는 것"이 목표다.

- [x] `Mission1/ConsoleMVC/docs/PLAN.md`·소스를 읽고, 이 저장소가 채택할 MVC 계층
      구조(Model/View/Controller 폴더 규칙, 콘솔 입출력 추상화 인터페이스)를
      확정한다. `ConsoleMVC`가 검증한 "메뉴 표시 → 입력 처리 → 상태 변경" 왕복
      구조를 이 저장소의 실제 7개 메뉴(시료 관리/시료 주문/승인·거절/모니터링/
      생산 라인/출고/메인)에 맞게 일반화해 골격(인터페이스 + 얇은 뼈대 구현)만
      먼저 세운다.
      - 완료: `ConsoleMVC`의 `IConsoleIO`(콘솔 I/O 추상화) / `ConsoleIO`(실제 구현) /
        `ConsoleView`(화면 렌더링) / `MenuController`("표시→입력→처리" 루프) 구조를
        그대로 가져와 `View::IConsoleIO`, `View::ConsoleIO`, `View::MainMenuView`,
        `Controller::MainMenuController`로 이식했다. `MainMenuView`/
        `MainMenuController`는 시료 등록 전용이던 원본을 7개 메뉴(시료 관리/시료
        주문/승인·거절/모니터링/생산 라인/출고/종료)에 맞게 일반화했고, Phase 0
        범위이므로 각 업무 메뉴는 `showNotImplemented(menuName)` 스텁으로만
        연결했다(Phase 2~7에서 실제 동작 배선).
- [x] `Mission1/DataPersistence/docs/SPEC.md` ADR-003의 최종 결정(자체
      `JsonParsing` 라이브러리 vs `nlohmann-json` 폴백)과 실제 소스를 확인해,
      이 저장소에 동일 JSON 영속화 계층(`JsonValue`/`JsonParser`/`JsonWriter`/
      `JsonFileRepository` 또는 대응 `nlohmann-json` 래퍼)을 반입한다.
      `data/samples.json`(`id` 필드 기준)과 `data/orders.json`(`orderId` 필드
      기준) CRUD 저장소를 구성한다.
      - 완료: `Mission1/DataPersistence`가 실제로 채택한 것은 ADR-003의 "자체
        JsonParsing 라이브러리" 경로였다(`nlohmann-json`은 `vcpkg.json`에
        `nlohmann-fallback` feature로만 선언되어 있고 기본 의존성에는 없음 — 반입이
        막히지 않아 폴백을 쓰지 않았다는 뜻). 이 저장소도 동일하게 `JsonValue`/
        `JsonParser`/`JsonWriter`/`ICrudRepository`/`JsonFileRepository`를
        `src/Repository/Json/`, `src/Repository/`에 그대로 반입했고, 대응
        GoogleTest(`JsonValueTest`/`JsonParserTest`/`JsonWriterTest`/
        `JsonFileRepositoryTest`, 총 61개)도 함께 반입해 통과를 확인했다.
        `data/samples.json`은 `idField="id"`, `data/orders.json`은
        `idField="orderId"`로 `JsonFileRepository`를 구성할 수 있음을 스모크
        테스트로 확인했다(타입이 있는 `SampleRepository`/`OrderRepository`
        완성은 Phase 1 범위).
- [x] `Mission1/DataMonitor/src/Aggregator`(또는 대응 경로)의 상태별 집계·재고
      판정 순수 함수를 확인해, 이 저장소의 `monitoring.md` 요구사항(여유/부족/
      고갈 판정, 여유율 계산식 포함)에 맞게 이식한다. 원본이 읽기 전용
      단독 도구였던 것과 달리, 이 저장소에서는 같은 로직을 애플리케이션 내부
      모니터링 메뉴의 일부로 통합한다.
      - 완료: `OrderStatusSummary`/`StockStatus`(순수 함수 + 여유율 계산식,
        REJECTED/RELEASED 제외 규칙 포함)를 `src/Aggregator/`로 그대로 이식했고,
        `Mission1/DataMonitor`의 대응 GoogleTest(9개)도 이 저장소의
        `Model::Sample`/`Model::Order` 네임스페이스에 맞춰 반입해 통과를
        확인했다. 실제 모니터링 메뉴(Controller/View) 배선은 Phase 7에서 진행한다
        (Phase 0은 순수 로직 이식까지).
- [x] `Mission1/DummyDataGenerator`의 랜덤/시드 기반 더미 생성 로직을 검토하고,
      이 저장소에 실제로 반입할지(예: 개발/수동 테스트용 내부 커맨드 또는 별도
      개발 스크립트) 또는 반입하지 않고 참고만 할지 결정해 이 항목에 결론을
      기록한다(과제 요구사항 자체는 "테스트용 Dummy Data 생성"이 미션1 범위이므로,
      미션2 정식 메뉴에는 넣지 않는 것이 기본안이나 회귀 테스트 데이터 준비
      용도로는 재사용 가치가 있다).
      - **결론(확정)**: 반입하지 않는다. 실제 소스(`Mission1/DummyDataGenerator/
        src/Generator/`)를 확인한 결과 `IRandomEngine`/`SeededRandomEngine`(시드
        기반 `std::mt19937` 또는 `random_device`), `SampleGenerator`/
        `OrderGenerator`(유효 범위 내 랜덤 `Sample`/`Order` 생성),
        `SampleAppendService`/`OrderAppendService`(기존 리포지토리에 append)로
        구성된 독립 CLI 도구였다. 이 저장소(미션2)의 7개 메뉴 어디에도 "랜덤 더미
        데이터 생성" 기능은 요구되지 않으므로(PRD/features 어디에도 해당 메뉴
        없음) 정식 메뉴로는 반입하지 않는다. 다만 위 예시 데이터
        (`data/samples.json`, `data/orders.json`)와 스모크 테스트용 한글 데이터는
        `DummyDataGenerator`가 정의한 필드 형식(랜덤 대신 수동 작성)을 참고해
        구성했다 — 즉 코드는 가져오지 않되 데이터 형식·아이디어만 참고했다.
        회귀 테스트 데이터가 더 필요해지면 그때 별도 개발 스크립트로 반입 여부를
        다시 검토한다.
- [x] `vcpkg.json` (`gtest`(GoogleMock 포함), 위에서 결정한 JSON 라이브러리),
      `SampleOrderSystem.slnx` + `SampleOrderSystem`(App), `SampleOrderSystem.Tests`
      (GoogleTest/GoogleMock), C++20 / v145 설정.
      - 완료: `vcpkg.json`(`gtest` 의존성 + `nlohmann-fallback` feature 선언),
        `SampleOrderSystem.slnx`/`SampleOrderSystem.vcxproj`/
        `SampleOrderSystem.Tests.vcxproj` 생성(C++20 `stdcpp20`, `v145` 툴셋,
        `Mission1/DataMonitor`의 vcpkg 통합 방식 — `VcpkgRoot`/`VcpkgInstalledDir`
        명시 + `vcpkg.props`/`vcpkg.targets` 직접 import — 그대로 재사용). MSBuild로
        Debug|x64 빌드 성공 확인(아래 "빌드 확인" 참고).
- [x] 디렉터리 골격 확정 (`src/Model/`, `src/Repository/`, `src/Controller/`,
      `src/View/`, `src/Aggregator/`, `tests/`, `data/` — Mission1 4개 PoC의 경로
      규칙을 최대한 재사용).
- [x] `.editorconfig` 반영 확인, 두 프로젝트 모두 `/utf-8` 컴파일러 옵션 설정
      (`../CLAUDE.md` 5절, `docs/SPEC.md` ADR-006).
- [x] 스모크 테스트: gtest 빌드 확인 + 반입한 JSON 라이브러리로 `data/samples.json`
      예시 파일 파싱 1건 + 한글 시료명/고객명이 포함된 예시 데이터 저장→재실행→
      콘솔 출력 왕복 확인.
      - 완료: `tests/Phase0SmokeTest.cpp`에 (1) gtest 빌드/실행 확인, (2)
        `data/samples.json`/`data/orders.json` 예시 파일(한글 포함) 파싱, (3)
        `JsonWriter`→저장→`JsonParser`재로딩 및 `JsonFileRepository` 재오픈 한글
        왕복, (4) `View::configureConsoleForUtf8()` 무예외 호출 + `FakeConsoleIO`
        경유 한글 문자열 무손실 왕복을 모두 구현했다. 실제 콘솔 코드페이지
        (`SetConsoleOutputCP(CP_UTF8)`) 자체의 육안 확인은 자동 테스트로 대체할 수
        없어 `SampleOrderSystem.exe`를 직접 실행해 한글 메뉴가 정상 출력됨을 확인
        했다(아래 "빌드 확인" 참고). 다만 PowerShell로 표준입력을 파이프(`|`)할
        때 첫 줄 입력이 깨지는 현상을 발견했는데, 이는 파이프된 stdin과 콘솔
        코드페이지 설정이 상호작용하는 Windows 콘솔 자체의 알려진 특성으로 보이며
        (자동화된 `FakeConsoleIO` 테스트에서는 재현되지 않음), 실제 대화형 콘솔
        (Windows Terminal에서 직접 타이핑)에서는 발생하지 않을 것으로 예상된다.
        Phase 8 `verify` 단계에서 대화형 실행으로 재확인이 필요하다.

## Phase 1 — 도메인 모델 + 영속성 (TDD 필수)

- [x] `Sample`/`Order`/`OrderStatus`(`docs/SPEC.md` 2절, `productionQueuedAt`
      포함) 모델 구현 및 JSON 직렬화/역직렬화. **이 Phase 완료 시점에 필드 구성을
      확정(freeze)한다** — Phase 2 이후 여러 작업을 병렬로 진행할 계획이라면(아래
      "병렬 진행 가이드" 참고) 이 구조체가 공통 기준선이므로 이후 임의로 필드를
      추가/변경하지 않는다.
      - 완료: `src/Model/Sample.h`/`src/Model/Order.h`는 Phase 0에서 이미
        `productionQueuedAt`을 포함해 이식돼 있었다(확인 결과 필드 누락 없음 —
        추가 보강 불필요). `Order::status`는 Aggregator(Phase 0에서 이식된
        `OrderStatusSummary`/`StockStatus`)가 이미 문자열 비교로 구현돼 있어
        하위 호환을 위해 C++ `enum class`로 바꾸지 않고, 유효 상태 문자열
        5종(`RESERVED`/`REJECTED`/`PRODUCING`/`CONFIRMED`/`RELEASED`)을
        `src/Model/OrderStatus.h`(`Model::OrderStatus` 네임스페이스 상수 +
        `isValid()`)로 고정(freeze)했다. JSON 직렬화/역직렬화는
        `src/Repository/SampleJson.h/.cpp`, `src/Repository/OrderJson.h/.cpp`로
        구현(옵셔널 필드는 JSON `null` 왕복, 누락 필드는 예외 없이 기본값).
- [x] `data/samples.json`, `data/orders.json` CRUD 저장소 완성(파일 없음/빈
      배열/손상 케이스에서 안전하게 처리).
      - 완료: `src/Repository/SampleRepository.h/.cpp`(idField="id"),
        `src/Repository/OrderRepository.h/.cpp`(idField="orderId")를
        `JsonFileRepository` + `SampleJson`/`OrderJson` 조합으로 구현했다.
        Phase 0 지연 검토에서 발견한 문제를 이 Phase에서 함께 반영: 기존
        `JsonFileRepository::Load()`는 손상된 JSON 파일을 만나면 예외를
        전파했는데(`data/*.json`이 손상됐을 때 앱 전체가 죽는 문제), 이제
        파싱 실패/최상위가 배열이 아닌 경우 모두 빈 배열로 안전하게 시작하도록
        수정했다(`CLAUDE.md` 6절에 따라 손상 픽스처는 런타임 임시 파일이 아닌
        커밋된 고정 파일 `tests/test_data/corrupted_samples.json`,
        `tests/test_data/corrupted_orders.json`, `tests/test_data/empty_array.json`
        사용).
- [x] 생산 큐는 별도 파일 없이 `PRODUCING` 상태 `Order`의 파생 뷰로 구현
      (`docs/SPEC.md` 2.4).
      - 완료: `src/Aggregator/ProductionQueue.h/.cpp`(`deriveProductionQueue`)로
        구현. `PRODUCING` 상태만 필터링하고 `productionQueuedAt` 오름차순(FIFO)으로
        정렬하는 순수 함수다.
- [x] **공유 순수 함수(도메인 유틸)**: 실 생산량 계산(`ceil(부족분 / yield)`)과
      총 생산 시간 계산(`avgProductionTimeMin * 실 생산량`)을 Phase 4/5가 각자
      다시 구현하지 않고 공통으로 가져다 쓸 수 있도록 이 Phase에서 먼저
      구현·테스트한다(예: `src/Domain/ProductionCalculator`). Phase 4(승인 시
      생산량 확정)와 Phase 5(생산 큐 진행 계산)가 이 함수를 공유하므로, 두 Phase가
      서로의 완료를 기다리지 않고 병렬로 진행하려면 이 함수가 Phase 1에서 먼저
      나와 있어야 한다.
      - 완료: `src/Domain/ProductionCalculator.h/.cpp`(`Domain::calculateProductionPlan`)로
        구현. 입력은 `quantity`/`stockQty`/`yield`/`avgProductionTimeMin`,
        출력은 `ProductionPlan{actualProductionQty, totalProductionTimeMin}`.
        기존 `src/Aggregator/`(모니터링 전용 집계)와 구분해 Phase 4/5가 재사용할
        범용 도메인 계산은 새 `src/Domain/` 폴더에 배치했다(PLAN이 제시한 두
        옵션 중 전자를 채택).

## Phase 2 — 시료 관리

- [x] `docs/features/sample-management.md` Acceptance Criteria 구현: 시료 등록,
      목록 조회(+재고 표시), 이름 검색.
      - 완료: `src/Controller/SampleManagementController.h/.cpp` +
        `src/View/SampleManagementView.h/.cpp`로 구현. Red(`2b79a5a`) →
        Green(`1f1cebf`) → Refactor(`2745e73`) 커밋 이력 확인(2026-07-15
        orchestrator 검증 세션, spec-check/code-reviewer/document-checker
        3종 모두 확인 완료).
- [ ] Controller/View 계층에서 실제 메뉴로 노출(`MainMenuController` 배선은
      Phase 8 범위 — 이 트랙에서는 보류).

## Phase 3 — 시료 주문(접수)

- [x] `docs/features/order-intake.md` 구현: 시료 ID 검증, 주문번호 채번,
      `RESERVED` 상태 생성.
      - 완료: `src/Controller/OrderIntakeController.h/.cpp` +
        `src/View/OrderIntakeView.h/.cpp`로 구현. Acceptance Criteria 5개
        (유효 접수 시 `RESERVED` 주문 생성, 존재하지 않는 시료 ID 거부, 수량
        0 이하 거부, 주문번호/접수시각 자동 채번, 접수 단계 재고 불변)를
        전용 테스트 17개로 커버(`NowProvider` 주입으로 접수 시각 결정적
        테스트, ADR-002 준수). 전체 회귀 141/141 PASS 확인(2026-07-15
        orchestrator 검증 세션). `MainMenuController` 배선은 Phase 8 범위로
        보류.

## Phase 4 — 주문 승인 / 거절

- [x] `docs/features/order-approval-rejection.md` 구현: 재고 충분/부족 분기,
      승인 시 `CONFIRMED`/`PRODUCING` 전환, 거절 시 `REJECTED` 전환.
      - 완료: 판정 로직은 `src/Controller/OrderApprovalDecision.h/.cpp`
        (`Controller::decideApproval`/`decideRejection`, 순수 함수 — I/O 없음)로
        구현했다. `stockQty >= quantity`면 재고를 즉시 차감하고 `CONFIRMED`,
        그렇지 않으면 `PRODUCING`으로 전환한다(재고는 이 시점에 모두 소비된
        것으로 간주해 0으로 만든다). `decideRejection`은 상태만 `REJECTED`로
        바꾸고 재고/생산 큐는 건드리지 않는다. 이 판정을 실제 메뉴 플로우로
        묶는 오케스트레이션은 `src/Controller/OrderApprovalController.h/.cpp`
        (`OrderApprovalController::process`)로 구현했다 — `OrderRepository`/
        `SampleRepository`에서 `RESERVED` 주문만 필터링해 목록으로 보여주고
        (`RESERVED`가 아닌 주문은 목록/선택 대상에서 완전히 제외), 번호 선택 ->
        재고 확인 표시 -> 승인/거절 선택 -> 판정 적용 -> 두 Repository에 결과
        영속화 -> 결과 표시까지의 왕복을 담당한다. 화면 표시는
        `src/View/OrderApprovalView.h/.cpp`가 담당한다(계층 분리: Controller는
        입출력 문자열 파싱/조합만, 실제 문구는 View). GoogleTest
        (`OrderApprovalDecisionTest` 6개, `OrderApprovalViewTest` 10개,
        `OrderApprovalControllerTest` 6개, 총 22개, 전체 회귀 146개 모두 포함)로
        RESERVED 필터링/승인(충분·부족)/거절/잘못된 선택 케이스를 모두 커버했다.
        `MainMenuController` 배선(실제 메뉴 3번에 연결)은 Phase 8 범위이므로
        아직 하지 않았다 — 이 Phase는 기능 자체(Controller/View/Domain)만
        완성한다.
- [x] 재고 부족 시 실 생산량은 Phase 1에서 만든 공유 순수 함수(`ceil(부족분 /
      yield)`)를 그대로 호출해 사용한다(이 Phase에서 새로 만들지 않는다).
      - 완료: `OrderApprovalDecision::decideApproval`과
        `OrderApprovalController::process`가 새 계산식을 만들지 않고
        `Domain::calculateProductionPlan`(Phase 1, `src/Domain/
        ProductionCalculator.h`)을 그대로 호출한다. `actualProductionQty`는
        `ceil(부족분 / yield)`, 총 생산 시간은 `avgProductionTimeMin * 실
        생산량`으로 계산된 값을 그대로 사용함을 테스트로 확인했다(부족분 170,
        yield 0.88 -> 194 케이스).
- [x] `PRODUCING` 전환 시 `productionQueuedAt`을 현재 시각으로 기록한다
      (`docs/features/lazy-production-progress.md` 참고).
      - 완료: `decideApproval`은 "현재 시각"을 `nowIso8601` 문자열 파라미터로
        주입받아(시스템 시계를 직접 호출하지 않음, ADR-002) `PRODUCING` 전환
        시에만 `productionQueuedAt`에 그대로 기록한다. `CONFIRMED`로 즉시
        전환되는 경우 `productionQueuedAt`은 계속 비어 있다(`std::nullopt`).
        `OrderApprovalController`는 생성자에서 `std::function<std::string()>
        nowProvider`를 주입받아 `decideApproval` 호출 시 그 결과를 넘긴다 —
        실제 시스템 시계 연결(`std::chrono::system_clock::now()` -> ISO8601
        변환)은 Composition Root(`main.cpp`)를 만지는 Phase 8에서 연결한다.
        `OrderRepository::update`로 `productionQueuedAt`이 `data/orders.json`
        (대응 fixture)에 실제로 저장됨을 `OrderApprovalControllerTest`로
        확인했다.

## Phase 5 — 생산 라인

- [x] `docs/features/production-line.md` 구현: FIFO 생산 큐 조회, 생산 진행
      표시, 생산 완료 시 `PRODUCING` → `CONFIRMED` 전환 및 재고 갱신.
      - 완료: `src/Controller/ProductionLineController.h/.cpp`가
        `Repository::OrderRepository`/`Repository::SampleRepository`에서 읽어
        `Aggregator::deriveProductionQueue()`로 `PRODUCING` 큐(FIFO)를 뽑고,
        `Domain::recalculateProductionProgress()`로 재계산한 뒤 완료 전환분(상태
        `CONFIRMED` 전환 + 재고 반영)을 저장소에 다시 쓴다.
        `src/View/ProductionLineView.h/.cpp`가 "현재 처리 중 1건 + 대기 중
        목록(FIFO)"을 표시하고, 큐가 비어 있으면 `showEmptyQueue()`로
        "생산 대기 없음"을 안전하게 표시한다. 실 생산량/실 생산 시간은 Phase
        1의 공유 함수(`Domain::calculateProductionPlan`)를 그대로 재사용한다
        (이 Phase에서 새로 만들지 않음). 실제 시스템 시계 호출(`std::chrono::
        system_clock::now()`)은 `ProductionLineController::run()`에서만
        이루어진다. `MainMenuController` 배선은 Phase 8 범위라 손대지 않았다.
- [x] `docs/features/lazy-production-progress.md` 구현: `productionQueuedAt`
      기록(Phase 4의 승인 로직과 연계) + "현재 시각"을 파라미터로 받는 순수
      재계산 함수(백그라운드 타이머 없음). 프로그램 시작 시/생산 라인·모니터링
      메뉴 진입 시 재계산을 트리거하도록 연결한다.
      - 완료: `src/Domain/TimeUtil.h/.cpp`(ISO8601 문자열 <-> `time_point` 순수
        변환, UTC 고정, 시스템 시계 미호출)와
        `src/Domain/ProductionProgressRecalculator.h/.cpp`
        (`recalculateProductionProgress`, 순수 함수 - "현재 시각"을 파라미터로
        받음)로 구현. `productionQueuedAt` 기록 자체(승인 로직, Phase 4)는 이
        트랙 범위가 아니므로 손대지 않았다 — 병렬 진행 가이드대로 "그 필드가
        채워져 있다고 가정"한 상태로 개발·테스트했다. 재계산 트리거 연결은
        `ProductionLineController::run()`이 호출될 때마다 실행되는 것으로
        구현했다(프로그램 시작 시/모니터링 메뉴 진입 시 연결은 Phase 8의
        `MainMenuController` 배선 범위).
- [x] Unit Test: 고정된 "현재 시각" 값을 주입해 (a) 완료 시각을 지난 주문의
      자동 전환+재고 반영, (b) 아직 진행 중인 주문의 진행률/예상 완료 시각
      계산, (c) 여러 건이 한 번에 완료 처리되는 케이스(프로그램을 오래 꺼둔
      경우)를 각각 검증한다.
      - 완료: `tests/Domain/ProductionProgressRecalculatorTest.cpp`에 (a)
        `TransitionsToConfirmedAndAddsStockWhenCompletionTimeHasPassed`, (b)
        `StillProducingOrderReportsProgressAndExpectedCompletion`, (c)
        `MultipleOrdersCompleteAtOnceAfterLongDowntimeInFifoOrder`를 각각
        구현했고, 추가로 클램프/FIFO 시작 시각 보정/방어적 스킵 케이스까지
        총 7개 테스트로 검증(고정 `time_point`만 주입, 시스템 시계 미호출).
        `tests/Domain/TimeUtilTest.cpp`(4개), `tests/View/
        ProductionLineViewTest.cpp`(3개), `tests/Controller/
        ProductionLineControllerTest.cpp`(3개, 실제 `OrderRepository`/
        `SampleRepository` 파일 기반 통합 테스트)도 함께 구현. 전체 회귀
        141/141 PASS 확인(MSBuild Debug|x64 빌드).

## Phase 6 — 출고 처리

- [x] `docs/features/shipment-release.md` 구현: `CONFIRMED` 목록 조회, 출고
      실행 시 `RELEASED` 전환.
      - 완료: 판정 로직은 `src/Controller/ShipmentReleaseDecision.h/.cpp`
        (`Controller::decideRelease`, 순수 함수 — I/O 없음)로 구현했다.
        `CONFIRMED` 주문의 상태만 `RELEASED`로 전환하고 다른 필드는 그대로
        유지한다. 이 판정을 실제 메뉴 플로우로 묶는 오케스트레이션은
        `src/Controller/ShipmentReleaseController.h/.cpp`
        (`ShipmentReleaseController::process`)로 구현했다 —
        `OrderRepository`/`SampleRepository`에서 `CONFIRMED` 주문만 필터링해
        목록으로 보여주고(`CONFIRMED`가 아닌 주문은 목록/선택 대상에서 완전히
        제외), 번호 선택 -> 판정 적용 -> `OrderRepository`에 결과 영속화 ->
        결과 표시까지의 왕복을 담당한다. 화면 표시는
        `src/View/ShipmentReleaseView.h/.cpp`가 담당한다(계층 분리:
        Controller는 입출력 문자열 파싱/조합만, 실제 문구는 View). 출고 처리
        시각은 `nowProvider`로 주입받아 `Model::Order.releasedAt`(`docs/SPEC.md`
        2.2절, 이 Phase에서 신규 추가한 공유 모델 필드)에 영속화하고 결과
        화면에도 동일 값을 표시한다 — 프로그램 재실행 후에도 값이 남아 조회
        시 활용할 수 있다(production-line의 `productionQueuedAt`과 동일한
        패턴). 공유 모델(`Order`) 변경이므로 `docs/PLAN.md` "병렬 진행 가이드"
        2항에 따라 이 필드 추가를 이 커밋에 포함해 베이스에 반영한다 — 다른
        트랙이 이후 이 브랜치 위로 rebase하면 자동으로 반영된다.
        GoogleTest(`ShipmentReleaseDecisionTest` 3개, `ShipmentReleaseViewTest`
        5개, `ShipmentReleaseControllerTest` 4개, `OrderJsonTest`의 `releasedAt`
        직렬화 검증 포함, 총 12개 신규)로 CONFIRMED 필터링/출고 실행/
        releasedAt 영속화/잘못된 선택/출고 대상 없음 케이스를 모두 커버했다
        (전체 회귀 212/212 PASS, MSBuild Debug|x64). `MainMenuController` 배선
        (실제 메뉴 6번에 연결)은 Phase 8 범위이므로 아직 하지 않았다 — 이
        Phase는 기능 자체(Controller/View/Domain)만 완성한다.

## Phase 7 — 모니터링 통합

- [x] `docs/features/monitoring.md` 구현: 상태별 주문 집계(REJECTED 제외),
      시료별 재고 상태(여유/부족/고갈) + 여유율 계산.
      - 완료: Phase 0에서 이미 이식된 `Aggregator::summarizeOrderStatus`/
        `Aggregator::evaluateStockStatus`(순수 집계/판정 로직, REJECTED 제외
        규칙과 여유율 계산식 포함)를 재구현하지 않고 그대로 재사용해,
        `src/View/MonitoringView.h/.cpp` + `src/Controller/
        MonitoringController.h/.cpp`로 실제 모니터링 메뉴 Controller/View를
        배선했다. `MonitoringController::process()`는 `OrderRepository`/
        `SampleRepository`에서 매번 새로 `findAll()`을 호출한 뒤 Aggregator
        순수 함수에 그대로 넘기고, 결과를 `MonitoringView`가 표시한다(계층
        분리: Controller는 조합만, 집계/판정 로직은 Aggregator, 화면 문구는
        View). `MonitoringViewTest`(4개)/`MonitoringControllerTest`(4개, 실제
        `OrderRepository`/`SampleRepository` fixture로 검증 - ADR-002 준수)로
        상태별 건수 표시, 데이터 없음/0건 처리, 재고 상태·여유율 표시, 저장소
        변경 후 재조회 시 최신 값 반영을 모두 커버했다. `MainMenuController`
        배선(실제 메뉴 4번에 연결)은 Phase 8 범위이므로 하지 않았다.
- [x] Phase 0에서 이식한 `Mission1/DataMonitor` 로직이 실제 애플리케이션
      데이터(다른 메뉴가 만든 `data/*.json` 변경분)에 대해 정확히 동작하는지
      확인.
      - 완료: `MonitoringControllerTest.ReflectsLatestDataAfterRepositoryChange`
        가 `OrderRepository::update()`로 주문 상태를 바꾼 뒤(RESERVED ->
        RELEASED) `MonitoringController::process()`를 재호출하면 상태별
        건수가 즉시 최신 값으로 바뀌어 표시됨을 확인했다(캐싱 없이 매 호출마다
        저장소를 다시 읽으므로 다른 메뉴의 변경분이 그대로 반영된다). 전체
        회귀 191/191 PASS 확인(MSBuild Debug|x64, 2026-07-15).

## 병렬 진행 가이드 (Phase 2~7)

Phase 번호는 순차 진행을 강제하는 순서가 아니다. 실제 하드 의존은 **Phase 0/1
(솔루션 골격 + 도메인 모델 + 공유 순수 함수 확정)** 과 **Phase 8(최종 통합/검증)**
뿐이다. Phase 1이 커밋되고 나면 Phase 2~7은 아래처럼 서로 독립적으로 진행할 수
있다(각자 Phase 1의 `Sample`/`Order` 모델과 공유 유틸 함수만 참조하고, 서로의
Controller/View 완성을 기다리지 않는다). TDD 필수 원칙(`../CLAUDE.md` 2절)은 병렬
트랙 각각에도 동일하게 적용된다 — 트랙 브랜치별로 자체 Red→Green→Refactor 이력을
남긴다.

| 병렬 트랙 | Phase | 비고 |
|---|---|---|
| A | 2 (시료 관리) | Phase 3과 완전 독립 |
| B | 3 (주문 접수) | 시료 조회는 Phase 1 Repository만 있으면 되므로 Phase 2 완료를 기다릴 필요 없음 |
| C | 4 (승인/거절 로직) | Phase 1의 공유 생산량 계산 함수만 있으면 fixture 데이터로 단위 테스트 가능 |
| D | 5 (생산 라인 + Lazy 재계산) | 마찬가지로 Phase 1만 있으면 됨. C(Phase 4)가 쓰는 `productionQueuedAt` 필드는 이미 Phase 1에서 확정돼 있으므로 C의 완료를 기다리지 않고 "그 필드가 채워져 있다고 가정"한 상태로 개발·테스트 가능 |
| E | 6 (출고 처리) | 순수 상태 전이(`CONFIRMED`→`RELEASED`), Phase 1만 있으면 됨 |
| F | 7 (모니터링) | `Mission1/DataMonitor`에서 이미 검증된 로직을 옮기는 작업이라 사실상 Phase 1 직후 가장 먼저 끝날 수 있는 트랙 |

**Phase 0 내부도 병렬 가능**: ConsoleMVC 골격 확정 / DataPersistence 계층 반입 /
DataMonitor 로직 확인 / DummyDataGenerator 반입 여부 판단은 서로 다른 소스를
조사·설계하는 작업이라 지금 당장도 나눠 진행할 수 있다.

### git branch + merge로 병렬 진행 시 확인 사항

Phase 1까지 병합된 상태를 공통 베이스로 각 트랙을 별도 브랜치(예:
`feature/sample-management`, `feature/order-intake`,
`feature/approval-rejection`, `feature/production-line`,
`feature/shipment-release`, `feature/monitoring`)로 분기해 진행하고 이후 병합하는
방식은 **가능하다**. 다만 아래를 지켜야 충돌 없이 병합된다.

1. **분기 시점**: Phase 0/1이 먼저 병합된 커밋에서만 분기한다. 아직 이 저장소는
   최초 커밋조차 없으므로, "Phase 0/1 문서·골격 최초 커밋" → 그 커밋을 베이스로
   각 트랙 브랜치 분기 순서를 지킨다.
2. **공유 모델/유틸은 트랙 브랜치에서 변경 금지**: `Sample`/`Order` 구조체와
   Phase 1의 공유 생산량 계산 함수는 베이스에 이미 확정돼 있어야 한다. 트랙
   브랜치가 진행 중에 "필드가 하나 더 필요하다"는 걸 발견하면(이번에
   `productionQueuedAt`을 추가로 발견한 것과 같은 상황), 그 변경은 베이스
   브랜치에 먼저 반영하고 다른 트랙들은 그 이후에 rebase해야 한다 — 병렬
   브랜치끼리 서로 모델 필드를 다르게 건드리면 병합 시 의미 충돌(텍스트 충돌이
   아니라 로직 충돌)이 나기 쉽다.
3. **`.slnx`/`.vcxproj` 동시 수정은 병합 충돌의 주 원인**: 각 트랙이 새 `.cpp`/`.h`
   파일을 추가하면서 같은 프로젝트 파일(`ItemGroup`)에 줄을 추가하게 된다. 텍스트
   충돌 자체는 대부분 "같은 위치에 여러 줄 추가"라 수동 병합이 어렵지 않지만,
   **여러 브랜치를 한 번에(octopus) 병합하지 않고 하나씩 순서대로 병합 후 다음
   브랜치를 그 위에 rebase**하는 방식을 권장한다. main.cpp(Composition Root)는
   Phase 8에서만 수정하고, 트랙 브랜치들은 새 클래스 + 자체 테스트 파일 추가에만
   집중해 main.cpp 충돌을 원천적으로 피한다.
4. **병합 순서 자체는 기능적으로 무관**: A~F 트랙은 서로 논리적으로 독립이므로
   어떤 순서로 병합해도 동작에 문제가 없다. Phase 번호 순서로 병합하는 것은
   커밋 히스토리 가독성을 위한 선택일 뿐, 기술적 필수 조건은 아니다.
5. **Phase 8은 마지막에 단독으로 분기**: 모든 트랙 브랜치가 병합된 이후에
   분기해야 한다(메인 메뉴 Controller 배선과 전체 시나리오 검증은 다른 모든
   트랙의 산출물을 전제로 하는 유일한 하드 순차 지점).
6. **Claude Code로 실제 병렬 실행 시**: 트랙별로 `Agent` 툴을 `isolation:
   "worktree"` 옵션으로 각각 실행하면 각 트랙이 독립된 git worktree(자체 브랜치)
   에서 동시에 작업하고, 완료 시 브랜치명을 돌려받아 위 3~4번 규칙대로 순서대로
   병합하면 된다.

## Phase 8 — 메인 메뉴 통합 및 전체 플로우 검증

- [x] `docs/features/main-menu.md` 구현: 요약 정보 표시 + 전체 하위 메뉴 연결.
      - 완료: `MainMenuController`가 6개 업무 메뉴의 View/Controller를
        내부적으로 소유·조립하는 Composition 계층으로 확장됐다(main.cpp
        Composition Root는 `SampleRepository`/`OrderRepository`/`IConsoleIO`/
        `NowProvider`(`Domain::toIso8601(system_clock::now())`)만 준비해서
        넘긴다). 메인 메뉴 진입 시마다 `SampleRepository`/`OrderRepository`를
        다시 읽어 요약 정보(등록 시료 종수, 총 재고 합계, 전체 주문 건수 -
        REJECTED 포함 확정, `Aggregator::summarizeOrderStatus`의
        `producingCount`로 생산라인 대기 건수)를 계산해 표시한다. 각 메뉴
        번호는 해당 Controller의 `run()`(시료 관리/시료 주문/생산 라인 -
        서브메뉴 반복 또는 단일 사이클) 또는 `process()`(승인·거절/모니터링/
        출고 - 단일 사이클)를 호출하고 메인 메뉴로 복귀한다. Phase 0의
        `showNotImplemented` 스텁은 더 이상 쓰이지 않아 제거했다(View/테스트
        모두). `SampleOrderSystem.vcxproj`(App)에 Phase 2~7 소스가 그동안
        Tests 프로젝트에만 등록돼 있어 추가로 배선했다.
- [x] `verify` skill: 시료 등록 → 주문 접수 → 승인(재고 충분 1건) → (생산
      완료 대기 - 실제 시스템 시계로 자동 lazy 완료 확인) → 출고 → 모니터링
      재조회까지 전체 시나리오를 실제 빌드(`SampleOrderSystem.exe`)로 왕복
      확인했다. 신규 시료 등록(`SMP-VERIFY`) → 접수(`ORD-20260715-0001`,
      RESERVED) → 승인(재고 충분, CONFIRMED 전환 + 재고 차감 43ea) → 생산
      라인 메뉴 진입 시 기존 PRODUCING 주문(`ORD-20260712-0002`)이 큐 등록
      시각을 지나 실제 시스템 시계로 자동 CONFIRMED 전환 + 재고 반영(+20ea)
      되는 것을 확인(Phase 5 lazy 재계산이 실제 앱에서도 동작) → 출고
      처리(`ORD-20260710-0001`, RELEASED + `releasedAt` 실제 타임스탬프
      영속화 확인, Phase 6에서 추가한 필드) → 모니터링 재조회(상태별 집계 +
      재고 여유율 정상 표시)까지 전부 `data/orders.json`/`data/samples.json`
      에 정확히 반영됨을 확인했다(검증 후 원본 fixture로 복구).
- [x] `code-review` skill 자가 점검 — `doc_temp/cleancode.md`,
      `doc_temp/refactoring_check.md`로 전체 코드베이스를 클린코드/SOLID
      관점에서 별도 검토했다(계층 누수 없음, LSP/ISP 위반 없음, TDD
      Red-Green-Refactor 이력은 각 Phase 완료 시 code-reviewer/spec-check/
      document-checker 3종 검증을 거침). 발견된 중복 함수 3종(정수 파싱
      관용구 5회, 상태 필터 2회, `findSampleName` 2회)은 지금 당장 기능에
      영향은 없어 별도 리팩토링 여부를 사용자와 논의 중이다.
- [x] README/PRD/features/PLAN 최신화, 전체 테스트 회귀 통과 확인.
      - `docs/features/main-menu.md` Acceptance Criteria 4개 `[x]` 갱신,
        REJECTED 포함 여부 결정 확정 서술 추가.
      - 전체 회귀 226/226 PASS(MSBuild Debug|x64), App 프로젝트(main.cpp)
        빌드/실행도 오류 0으로 확인.

## Phase 9 — 코드 스멜 정리 (Clean Code / SOLID 검토 후속)

`doc_temp/cleancode.md`, `doc_temp/refactoring_check.md`(Phase 8 완료 시점에
전체 코드베이스를 클린코드 1~2일차 기준 및 SOLID 5원칙 기준으로 별도 검토한
문서)에서 "지금 당장 고칠 가치가 있는 것"으로 분류한 항목만 범위로 한다 —
새 기능 추가가 아니라 기존 동작을 그대로 유지한 채 중복 코드만 제거하는
순수 리팩토링이므로, 추출 전후로 기존 GoogleTest(Phase 2~7, 226개)가 그대로
PASS해야 한다(리팩토링 정의: 외부 동작 유지 + 내부 구조 개선).

- [x] 정수 파싱 관용구 통합(`Controller/MenuInput.h` 신규, 순수 함수) —
      `OrderApprovalController.cpp`/`ShipmentReleaseController.cpp`의
      `tryParseSelection`(완전 동일 2회), `SampleManagementController.cpp`의
      `tryParseDouble`/`tryParseInt`, `OrderIntakeController.cpp`의
      `tryParsePositiveInt`, `MainMenuController.cpp`의 `tryParseMenuNumber`
      까지 총 5곳의 "`std::stoi` + 전체 소비 검사 + try/catch → bool/optional"
      관용구를 하나의 공용 유틸로 교체한다. 추출한 유틸 함수 자체의 단위
      테스트를 새로 추가한다(TDD 원칙 — 추출 자체는 기존 테스트로 커버되지만,
      새 공용 함수의 계약은 별도로 검증한다).
      - 완료: `Controller::tryParseInt`/`tryParseIntAtLeast`/
        `tryParseListSelection`(`src/Controller/MenuInput.h/.cpp`)로 통합.
        `MenuInputTest.cpp` 13개 신규(Red→Green 확인 후 5개 호출부를
        Refactor로 교체: `OrderApprovalController`/`ShipmentReleaseController`
        의 `tryParseSelection` → `tryParseListSelection`,
        `SampleManagementController`의 로컬 `tryParseInt` 제거(동일 시그니처라
        공용 함수로 대체), `OrderIntakeController`의 `tryParsePositiveInt` →
        `tryParseIntAtLeast(raw, 1)`, `MainMenuController`의
        `tryParseMenuNumber` → `tryParseInt`). `SampleManagementController`의
        `tryParseDouble`은 타입이 달라(double) 통합 대상이 아니므로 그대로 둠.
- [x] 주문 상태 필터 통합(`filterByStatus`, Model 계층) —
      `OrderApprovalController.cpp`의 `filterReservedOrders`,
      `ShipmentReleaseController.cpp`의 `filterConfirmedOrders`(완전 동일
      구조, 상태 상수만 다름)를 통합한다.
      - 완료: `Model::filterByStatus`(`src/Model/OrderFilter.h/.cpp`)로 통합.
        `Aggregator::deriveProductionQueue`(필터+정렬)와는 별개로 필터만
        수행하는 더 일반적인 함수로 분리(`OrderFilterTest.cpp` 3개 신규).
        두 Controller의 로컬 필터 함수 제거, `Model::filterByStatus(orders,
        Model::OrderStatus::RESERVED/CONFIRMED)` 호출로 교체.
- [x] `findSampleName` 통합(View 공용 유틸) — `OrderApprovalView.cpp`,
      `ShipmentReleaseView.cpp`에 완전 동일하게 중복된 함수를 통합한다.
      - 완료: `View::findSampleName`(`src/View/SampleLookup.h/.cpp`)로 통합
        (`SampleLookupTest.cpp` 3개 신규). 두 View의 로컬 함수 제거.
- [x] 통합 후 전체 회귀 재확인 + 각 Controller/View의 기존 테스트가 수정
      없이 그대로 통과하는지 확인(동작 유지 검증).
      - 완료: 신규 유틸 3종 + 단위 테스트 19개 추가 후 전체 회귀
        245/245 PASS(MSBuild Debug|x64, App/Tests 양쪽 빌드 오류 0). 기존
        Controller/View 테스트는 코드 한 줄도 수정하지 않고 그대로 통과 —
        리팩토링 정의(외부 동작 유지) 충족을 확인했다.

각 항목의 구체적 위치(파일:줄)와 계층 배치 근거(왜 Domain이 아니라 Controller/
View 계층인지)는 `doc_temp/refactoring_check.md` 2.1절을 그대로 따른다. 아래
두 항목은 이번 Phase 범위가 아니다(같은 문서 "우선순위" 절 — 다음 요구사항
변경 시점까지 보류 권장):
- `Order::status`를 `std::string`에서 `enum class`로 승격(Mission1 이식 코드
  하위 호환이 더 큰 가치).
- `OrderRepository&`/`SampleRepository&` Data Clumps를 `Repositories` 구조체로
  묶기(5번째 Controller가 같은 조합을 요구하는 시점까지 보류).
