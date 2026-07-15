# Mission 1 — PoC 공유 SPEC

> 이 문서는 Mission1 하위 4개 독립 Git 저장소(ConsoleMVC, DataPersistence, DataMonitor,
> DummyDataGenerator)가 공통으로 참조하는 상위 설계 문서다. 각 저장소는 제출 시 개별
> Public Repository이므로, 이 문서를 각 저장소의 `docs/SPEC.md`로 그대로 복사해
> 커밋하여 자기 완결적으로 유지한다 (원본은 이 파일).
>
> **이 저장소(SampleOrderSystem, 미션2)는 아래 4개 PoC 저장소가 검증한 산출물을
> 실제로 통합·재사용하는 최종 구현체다.** 문서 자체는 Mission1의 원본을 그대로
> 유지하되(도메인 모델/ADR의 정합성을 깨지 않기 위함), 이 저장소만의 통합 계획은
> `docs/PLAN.md` Phase 0("PoC 통합")에 별도로 기술한다.

## 1. 배경 요약 (원본: `[CRA_AI] Day3_개인과제_반도체시료관리.pdf`)

가상 반도체 회사 "S-Semi"는 시료(Sample)를 생산해 고객(연구소/팹리스/대학)에 납품한다.
주문 급증으로 엑셀/메모장 관리가 한계에 달해 콘솔 기반 "반도체 시료 생산주문관리
시스템"을 개발하기로 했다. 이 시스템 전체는 **미션2(SampleOrderSystem)** 에서 만든다.

**미션1은 미션2에 도입될 4가지 핵심 기술 요소를 PoC(Proof of Concept)로 먼저
검증하는 단계**이며, PoC 산출물은 그대로 미션2 구현에 재사용된다.

| PoC 항목 | 제출 Repository 이름 패턴 | 이 프로젝트에서의 폴더명 |
|---|---|---|
| MVC 스켈레톤 코드 | `ConsoleMVC-SoyoLee-0715` | `Mission1/ConsoleMVC` |
| 데이터 영속성 처리 | `DataPersistence-SoyoLee-0715` | `Mission1/DataPersistence` |
| 데이터 모니터링 Tool | `DataMonitor-SoyoLee-0715` | `Mission1/DataMonitor` |
| Dummy 데이터 생성 Tool | `DummyDataGenerator-SoyoLee-0715` | `Mission1/DummyDataGenerator` |

미션2 항목(`SampleOrderSystem-SoyoLee-0715`)이 바로 이 저장소다.

## 2. 도메인 모델 (4개 PoC 저장소 + 이 저장소 공통)

미션2 기능 명세(Chapter 2)에서 도출한 최소 도메인 모델. PoC 단계에서는 전체 주문
플로우(승인/거절/생산/출고)를 구현하지 않고, **각 PoC가 검증해야 할 기술 요소에
필요한 범위**만 이 모델의 부분집합으로 사용했다. 이 저장소(미션2)는 아래 모델
전체(주문 접수 → 승인/거절 → 생산 → 출고)를 실제로 구현한다.

### 2.1 Sample (시료)

| 필드 | 타입 | 설명 |
|---|---|---|
| `id` | string | 시료 ID, 예: `S-001` |
| `name` | string | 시료명, 예: `실리콘 웨이퍼-8인치` |
| `avgProductionTimeMin` | double | 평균 생산시간(분/ea) |
| `yield` | double | 수율 (0.0~1.0), = 정상 생산 시료 / 총 생산 시료 |
| `stockQty` | int | 현재 재고 수량 |

### 2.2 Order (주문)

| 필드 | 타입 | 설명 |
|---|---|---|
| `orderId` | string | 주문번호, 예: `ORD-20260416-0043` |
| `sampleId` | string | 대상 시료 ID |
| `customerName` | string | 고객명 |
| `quantity` | int | 주문 수량 |
| `status` | enum | 아래 2.3 참고 |
| `createdAt` | string(ISO8601) | 예약 접수 시각 |
| `actualProductionQty` | int (nullable) | 재고 부족 시 실 생산량 = `ceil(부족분 / yield)` |
| `productionQueuedAt` | string(ISO8601, nullable) | **이 저장소(미션2)에서 추가**: 재고 부족으로 생산 큐에 등록된 시각(`RESERVED`→`PRODUCING` 전이 시각). 즉시 `CONFIRMED`로 처리된 주문은 비어 있음. 상세: `docs/features/lazy-production-progress.md` |
| `releasedAt` | string(ISO8601, nullable) | **이 저장소(미션2)에서 추가**: 출고 처리 시각(`CONFIRMED`→`RELEASED` 전이 시각). `RELEASED`로 전환되지 않은 주문은 비어 있음. 프로그램 재실행 후에도 값이 남아 재조회 시 활용할 수 있도록 영속화한다. 상세: `docs/features/shipment-release.md` |

### 2.3 주문 상태 (Order Status)

| 상태 | 의미 |
|---|---|
| `RESERVED` | 주문 접수 |
| `REJECTED` | 주문 거절 (정상 흐름 제외, 모니터링에서 무시) |
| `PRODUCING` | 승인 완료, 재고 부족으로 생산 중 |
| `CONFIRMED` | 승인 완료, 출고 대기 중 |
| `RELEASED` | 출고 완료 |

> **원본 PDF 표기 편차 정리**: 슬라이드 8페이지 표는 `RELEASE`, 7페이지 흐름도는
> `RELEASED`로 다르게 표기되어 있다. 상태값은 형용사/과거분사 계열
> (RESERVED/REJECTED/CONFIRMED)로 통일하는 것이 자연스러워 **`RELEASED`로 표준화**한다.
> 각 저장소 PRD/코드에서 이 표기를 그대로 따른다.

### 2.4 생산 큐 (Production Queue)

별도 저장소를 두지 않고 `status == PRODUCING` 인 Order를 승인 시각(FIFO) 순으로
정렬한 파생 뷰로 취급한다 (ADR-004 참고).

## 3. 공유 아키텍처 결정 (ADR)

### ADR-001 — 빌드 환경: Visual Studio 네이티브 프로젝트

과제 요구사항이 "Visual Studio 프로젝트 생성"을 명시하고, `coding-convention.md`가
Visual Studio 2026 (v145 툴셋) / C++20을 대상으로 한다. 따라서 CMake 대신
**`.slnx` + `.vcxproj` 네이티브 MSBuild 프로젝트**를 기본으로 한다.
각 저장소는 `App` 프로젝트(콘솔 실행 파일)와 `Tests` 프로젝트(GoogleTest/GoogleMock)를
솔루션에 포함한다.

### ADR-002 — 패키지 관리: vcpkg manifest 모드

GoogleTest/GoogleMock, JSON 라이브러리를 `vcpkg.json` (manifest mode)으로 관리한다.
vcpkg의 `gtest` 포트는 `GTest::gtest`, `GTest::gtest_main`과 함께 `GTest::gmock`,
`GTest::gmock_main` 타겟을 함께 제공하므로 별도 패키지 추가 없이 gmock을 쓸 수 있다.
Visual Studio가 솔루션 열람 시 자동으로 복원하도록 `vcpkg integrate install` 전제.

**Mock 사용 범위**: `.claude/skills/test-driven-development/SKILL.md`의 원칙대로,
파일 I/O·시간·난수 등 **외부 의존성에 한해서만** gmock을 사용한다. 순수 로직(도메인
검증 규칙, 집계 계산 등)은 실제 객체로 테스트하고, mock으로 도배하지 않는다.
저장소별 적용 지점:

| 저장소 | Mock 대상 후보 |
|---|---|
| ConsoleMVC | Controller 테스트 시 콘솔 입출력을 인터페이스로 추상화해 대체 |
| DataPersistence | 파일 시스템 접근(`IFileStore` 등)을 추상화해 손상/권한 오류 등 실제로 재현하기 어려운 케이스 시뮬레이션 |
| DataMonitor | 데이터 리더를 추상화해 파일 변경 타이밍에 의존하지 않고 갱신 로직 테스트 |
| DummyDataGenerator | 난수 엔진을 인터페이스로 주입해 결정적 값으로 생성 로직 검증 (시드 자체는 실제 엔진으로도 검증 가능하므로 mock은 보조 수단) |

### ADR-003 — JSON 라이브러리: nlohmann/json (기본) / 자체 JsonParsing 라이브러리 (DataPersistence)

- 기본값: 헤더 온리, 업계 표준, `vcpkg`에 `nlohmann-json` 패키지로 존재, 러닝커브
  낮음. 대안(RapidJSON, JsonCpp)은 API가 더 장황하여 PoC 단계 생산성에 불리해 기각.
- **`DataPersistence`는 예외적으로 사용자가 사전에 직접 구현해 둔 JSON 라이브러리
  (`https://github.com/Soyo-Lee/Json-Parsing.git`)를 우선 재사용한다.** 확인 결과
  이 라이브러리는 이미 `JsonValue`(Null/Bool/Number/String/Array/Object,
  `std::variant` 기반) / `JsonParser` / `JsonWriter` / `JsonFileRepository`
  (`ICrudRepository` 구현, 파일 경로+ID 필드명을 주입받는 CRUD 저장소) 구조를
  갖추고 있어, 이 PoC의 목표(JSON 영속성 + CRUD)와 거의 그대로 일치한다. 각
  클래스마다 대응하는 GoogleTest 테스트(`JsonValueTest.cpp`,
  `JsonParserTest.cpp`, `JsonWriterTest.cpp`, `JsonFileRepositoryTest.cpp`)도
  이미 존재해 그대로 반입해 검증할 수 있다.
  - `coding-convention.md`의 예시 코드(`JsonParser`, `JsonValue`, `LoadResult` 등)가
    이미 이 라이브러리와 동일한 네이밍/구조를 쓰고 있어 컨벤션 정합성도 높다.
  - `nlohmann-json`(vcpkg)은 이 저장소에서 **폴백**으로만 남긴다 — Phase 0에서
    자체 라이브러리 반입을 시도해보고, 반입이 막히는 지점(C++20 미호환, 라이선스
    누락 등)이 있으면 그 부분만 nlohmann/json으로 대체한다.
  - `DataMonitor`/`DummyDataGenerator`는 이 변경의 영향을 받지 않는다 — 세
    저장소가 공유하는 것은 ADR-004의 **JSON 텍스트 스키마**이지 구현 라이브러리가
    아니므로, 서로 다른 파서를 써도 상호운용에는 문제가 없다. 두 저장소는 당분간
    `nlohmann-json`을 유지한다.
- Phase 0에서 (DataPersistence 제외) 각 저장소 vcpkg.json에 `nlohmann-json` 의존성을
  추가하고, "hello json" 수준의 직렬화 테스트로 연동을 검증한다.
- **이 저장소(미션2)는 위 4개 PoC 중 `DataPersistence`가 검증한 JSON 영속화 계층을
  그대로 이어받는다.** `Mission1/DataPersistence`가 자체 `JsonParsing` 라이브러리를
  반입해 사용했다면 이 저장소도 동일 라이브러리 기반으로 통합하고, 폴백으로
  `nlohmann-json`을 사용했다면 그대로 이어받는다 — 실제 채택 여부는
  `Mission1/DataPersistence`의 최종 산출물을 확인해 `docs/PLAN.md` Phase 0에서
  결정한다.

### ADR-004 — 데이터 저장 포맷과 위치

- 저장 위치: 각 저장소 실행 파일 기준 `data/` 디렉터리.
- 파일: `data/samples.json` (Sample 배열), `data/orders.json` (Order 배열).
- 생산 큐는 별도 파일로 저장하지 않고 `orders.json`에서 파생한다 (2.4 참고).
- 모든 저장소(ConsoleMVC 제외 가능, 나머지 3개는 필수)가 이 스키마를 그대로 읽고
  쓸 수 있어야 상호운용이 성립한다 — 즉 `DummyDataGenerator`가 만든 데이터를
  `DataMonitor`가 그대로 관찰할 수 있어야 한다. 이 저장소(미션2)도 동일 스키마를
  그대로 채택해, 4개 PoC가 만든 데이터/도구가 이 저장소에서도 호환되게 한다.
- `DataPersistence`가 `JsonFileRepository`(ICrudRepository)를 쓸 경우, 생성자의
  "ID 필드명" 파라미터를 `data/samples.json`에는 `id`, `data/orders.json`에는
  `orderId`로 각각 지정해 2.1/2.2의 필드명과 그대로 맞춘다.

### ADR-005 — 저장소 간 관계

4개 PoC는 코드를 공유하지 않는 **독립 Git 저장소**이지만, ADR-004의 JSON 스키마라는
**데이터 계약(Data Contract)**을 공유한다. `ConsoleMVC`는 스켈레톤 검증이 목적이라
데이터 계약을 최소로만 사용해도 무방하지만, `DataPersistence` / `DataMonitor` /
`DummyDataGenerator`는 반드시 동일 스키마를 따른다. **이 저장소(SampleOrderSystem)는
4개 PoC와도 코드를 공유하지 않는 독립 저장소이지만, 같은 데이터 계약을 따르면서
4개 PoC 각각이 검증한 구조(MVC 골격/영속화/모니터링/더미 생성)를 자신의 소스
트리 안으로 재작성/이식(포팅)해 통합한다.** 즉 다른 저장소를 참조(submodule 등)하지
않고, 검증된 설계를 이 저장소 컨벤션에 맞게 다시 구현하는 방식이다.

### ADR-006 — 한글 인코딩 (소스/데이터/콘솔 전 구간 UTF-8)

메뉴 문구, 시료명, 고객명 등 한글 문자열을 다루는 프로젝트이므로, "소스 파일 →
컴파일 → 콘솔 출력 → JSON 저장" 전 구간에서 인코딩이 어긋나면 글자가 깨진다.
아래 4가지를 세트로 적용해야 안전하다 (하나라도 빠지면 특정 환경에서 깨짐).

1. **소스 파일 저장 인코딩**: `.editorconfig`로 `*.h`/`*.hpp`/`*.cpp`/`*.cxx`/`*.cc`
   는 `charset = utf-8-bom`(BOM 포함 UTF-8)로 강제한다. MSVC(`cl.exe`)는 BOM이
   없는 소스 파일을 시스템 코드페이지(한국어 Windows 기준 CP949)로 오인할 수
   있어, BOM 없이 한글 리터럴을 넣으면 컴파일러가 다른 코드페이지로 잘못 해석해
   문자가 깨질 수 있다. 그 외 텍스트 파일(`*.md`, `*.json`, `*.yml` 등)은 BOM 없는
   `charset = utf-8`을 유지한다 (BOM이 있으면 일부 JSON 파서/도구가 깨질 수 있음).
2. **컴파일러 옵션**: 각 저장소의 `App`/`Tests` 프로젝트 모두 `/utf-8` 옵션
   (source-charset과 execution-charset을 모두 UTF-8로 고정)을 vcxproj에 명시한다.
   이 옵션을 켜두면 BOM 유무와 무관하게 소스/문자열 리터럴이 항상 UTF-8로
   해석·인코딩되어, 1번 규칙이 실수로 깨지더라도 이중 안전장치가 된다.
3. **콘솔 출력 코드페이지**: `main()` 시작 시 `SetConsoleOutputCP(CP_UTF8)` /
   `SetConsoleCP(CP_UTF8)` (`<Windows.h>`)를 호출해 콘솔 입출력 코드페이지를
   UTF-8로 맞춘다. 구형 `conhost.exe`는 글꼴에 따라 일부 문자가 각지게 보일 수
   있으므로, 실행/검증은 Windows Terminal 사용을 권장한다.
4. **JSON 데이터 파일**: `nlohmann/json`은 UTF-8을 기본으로 다루므로, 문자열
   필드(예: `name`, `customerName`)는 그대로 UTF-8로 저장하면 된다. 파일 저장 시
   BOM을 추가하지 않는다 (2번 항목과 동일한 이유).

Phase 0의 완료 기준에는 "한글 문자열을 포함한 메뉴/데이터를 저장→재실행→콘솔
출력까지 왕복했을 때 깨지지 않음"을 스모크 테스트로 포함한다.

## 4. Agentic Engineering 진행 방식 (4개 PoC 저장소 + 이 저장소 공통)

아래 원칙을 모든 저장소에 동일 적용한다.

1. **문서 우선**: `CLAUDE.md` → `PRD.md`(요구사항, 기술 언급 없음) → `features/*.md`
   (기능별 상세) → `PLAN.md`(Phase별 TODO, Phase 완료 후 폐기 가능) 순으로 작성/검토
   후에만 구현 착수. (이 목록의 경로는 각 저장소의 `docs/` 디렉터리 기준이다 —
   `CLAUDE.md`만 저장소 루트에 있고 나머지는 전부 `docs/` 아래에 있다.)
2. **Phase 분리**: 각 Phase는 작고 독립적으로 테스트 가능한 단위. Phase 완료 시
   커밋 초안만 제시하고, 사용자 승인 후 커밋 (5절 참고).
3. **Unit Test 필수 · TDD 적용 여부는 저장소별로 다르다**: PoC 4개는 미션2에 그대로
   반영될 **참고용 코드**였으므로, `.claude/skills/test-driven-development/SKILL.md`
   (Red-Green-Refactor)의 "실패하는 테스트 먼저" 순서를 엄격히 강제하지 않았다.
   **이 저장소(미션2, SampleOrderSystem)는 예외다 — TDD를 필수로 적용한다**
   (`CLAUDE.md` 2절). 모든 기능은 Red(실패하는 테스트)→Green(최소 구현)→Refactor
   순서로 구현하며, 구현을 먼저 하고 테스트를 나중에 채우는 방식은 허용하지
   않는다. (Mission1 4개 PoC 저장소는 기존대로 TDD 선택 사항이며, 이 문서의 이
   문단은 저장소별로 다르게 적용되는 유일한 예외 조항이다.)
4. **클린코드**: `conventions/coding-convention.md` (네이밍/파일구조/에러처리/금지사항)
   을 모든 코드에 적용.
5. **Skill/Agent 활용**:
   - `test-driven-development` skill — Mission1 PoC 4개 저장소에서는 선택적으로
     사용. **이 저장소(미션2)에서는 필수이며, 모든 기능 구현 착수 전에 먼저
     실행한다.**
   - `code-review` skill — Phase 완료 후 커밋 초안 작성 전, 변경분 자가 검토에 사용.
   - `verify` skill — 콘솔 앱 실행 후 실제 동작(메뉴 흐름, 데이터 파일 반영)을
     확인할 때 사용.
   - `Explore` subagent — 기존 코드/컨벤션 탐색이 필요할 때 사용 (직접 파일 경로를
     아는 경우는 생략).
   - 위 skill/agent 사용은 각 저장소 `CLAUDE.md`에도 동일 명시한다.

## 5. 커밋 승인 워크플로 (4개 PoC 저장소 + 이 저장소 공통 · 반드시 CLAUDE.md에 명시)

1. 각 Phase(또는 논리적 작업 단위) 완료 시, Claude는 **바로 커밋하지 않고** 커밋
   메시지 초안(Conventional Commits 형식, `conventions/commit-convention.md` 준수)을
   사용자에게 제시한다.
2. 사용자가 검토 후 "확인 내용 메시지"와 함께 커밋을 지시하면, Claude는 아래 형식의
   trailer를 커밋 메시지 본문 하단에 추가하여 커밋한다.

   ```
   Reviewed & Approved by : Soyo-Lee (확인 내용 메시지)
   ```

3. 사용자가 커밋을 명시적으로 지시하기 전까지는 어떤 이유로도 `git commit`을
   실행하지 않는다.

## 6. Phase 공통 프레임 (저장소별 세부는 각 `PLAN.md` 참고)

| Phase | 목표 (Mission1 PoC 4개 저장소 기준) |
|---|---|
| Phase 0 | 프로젝트 초기 설정 — VS 솔루션/프로젝트 생성, vcpkg(gtest/gmock, nlohmann-json) 세팅, `.editorconfig`+`/utf-8`+콘솔 코드페이지(ADR-006) 적용, 해당 저장소 골격(MVC 또는 도구 구조) 확인, "hello test" / "hello json" / 한글 왕복 출력 스모크 테스트 |
| Phase 1 | 도메인 모델 + JSON 직렬화 (Unit Test 필수, TDD는 선택) |
| Phase 2 | 저장소별 핵심 기능 (아래 7절) |
| Phase 3 | 통합/회귀 테스트, 클린업, README/문서 마감 |

> 이 저장소(미션2)의 Phase 구성은 위 공통 프레임을 그대로 따르지 않고, PoC
> 통합과 실제 업무 플로우(시료 관리 → 주문 접수 → 승인/거절 → 생산 → 출고 →
> 모니터링) 순서로 재구성한다. 세부는 `docs/PLAN.md` 참고.

## 7. 저장소별 핵심 기능 요약 (Mission1 PoC 4개)

| 저장소 | Phase 2 핵심 기능 |
|---|---|
| ConsoleMVC | 메뉴 표시(View) → 입력 처리(Controller) → 상태 변경(Model) 왕복이 되는 최소 MVC 골격. 시료 등록/조회 정도의 단순 유스케이스로 구조를 증명 |
| DataPersistence | Sample/Order CRUD + JSON 파일 영속화(재실행 후 데이터 유지), 저장/로드 실패 처리 |
| DataMonitor | `data/*.json`을 콘솔에서 실시간(주기적 재조회) 관찰, 상태별 주문 수·재고 현황 요약 표시 |
| DummyDataGenerator | 랜덤/시드 기반 Sample·Order 더미 데이터를 생성해 `data/*.json`에 추가(append), 재현 가능성을 위한 시드 옵션 |

## 8. 참고 원본 문서

> 아래 경로는 이 저장소의 `docs/` 디렉터리(이 문서 자신이 `docs/SPEC.md`로 놓이는
> 위치) 기준이다.

- `[CRA_AI] Day3_개인과제_반도체시료관리.pdf` — 기능 명세 원본
- `conventions/coding-convention.md` — C++ 코드 컨벤션
- `conventions/commit-convention.md` — 커밋 메시지 컨벤션
- `../.editorconfig` — 인코딩/포맷 규칙 원본 (ADR-006 근거, Mission1 4개 저장소와
  이 저장소에 동일 배포)
- `../.claude/skills/test-driven-development/SKILL.md` — TDD Skill 원본 (C++/GoogleTest/GoogleMock)
- `../../Mission1/ConsoleMVC`, `../../Mission1/DataPersistence`,
  `../../Mission1/DataMonitor`, `../../Mission1/DummyDataGenerator` — 이 저장소가
  통합·재사용하는 4개 PoC 원본 저장소 (Mission1 최상위 기준 상대 경로)
