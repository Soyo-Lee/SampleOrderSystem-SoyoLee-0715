# CLAUDE.md — SampleOrderSystem

이 파일은 Claude Code가 이 저장소에서 항상 지켜야 하는 규칙이다. 변경 빈도가 낮은
규칙만 담고, 세부 내용은 `docs/`로 분리한다.

## 1. 프로젝트 정체

- **미션2 — 반도체 시료 생산주문관리 시스템 (SampleOrderSystem)**. 가상 반도체 회사
  "S-Semi"의 시료(Sample) 주문 접수·승인/거절·생산·출고 전체 업무 플로우를 콘솔
  애플리케이션으로 구현하는 **실제 시스템**이다. 미션1과 달리 이 저장소는 기술
  요소를 검증만 하는 PoC가 아니라, 담당자가 실제로 사용할 것을 전제로 한 완성된
  제출물이다.
- **미션1 PoC 4개 산출물을 통합·재사용한다.** `Mission1/ConsoleMVC`(MVC 스켈레톤),
  `Mission1/DataPersistence`(JSON 영속화 CRUD), `Mission1/DataMonitor`(모니터링/
  집계 로직), `Mission1/DummyDataGenerator`(더미 데이터 생성)가 각각 검증한 구조와
  로직을 이 저장소의 소스 트리 안으로 포팅해 하나의 시스템으로 엮는다. 이 통합은
  다른 저장소를 참조(submodule 등)하는 방식이 아니라, 검증된 설계를 이 저장소
  컨벤션에 맞게 다시 구현하는 방식이다 (`docs/SPEC.md` ADR-005 참고). 통합 절차는
  `docs/PLAN.md` Phase 0에 구체적으로 정리되어 있다.
- 이 저장소는 4개 PoC와 코드를 공유하지 않는 **독립 Git 저장소**다. Mission1 하위
  저장소 파일을 직접 수정하지 않는다 — 참고만 한다.
- 상위 공유 SPEC: `docs/SPEC.md` (도메인 모델, ADR, Mission1 공통 Phase 프레임의
  원본. Mission1 4개 저장소와 이 저장소가 함께 참조하는 문서라 동일하게 복사되어
  있다).
- 요구사항 우선순위: `docs/PRD.md` → `docs/features/*.md` → `docs/PLAN.md`.

## 2. 반드시 지킬 것

1. **문서 우선순위**: 요구사항 변경은 문서를 먼저 고치고 검토받은 뒤 코드를 고친다.
2. **TDD 필수**: Mission1 4개 PoC와 달리 이 저장소는 **TDD(Red-Green-Refactor)를
   강제한다.** `.claude/skills/test-driven-development/SKILL.md`의 "실패하는
   테스트 먼저 작성 → 최소 구현으로 통과 → 리팩터링" 순서를 모든 기능 구현에
   예외 없이 따른다 — 구현 코드를 먼저 작성하고 테스트를 나중에 채우는 방식은
   허용하지 않는다. 도메인 로직(승인/거절 판정, 생산량 계산, 재고 판정, 상태
   전이 등)은 순수 함수/클래스로 분리해 GoogleTest로 커버하고, 콘솔 입출력·파일
   I/O·시간·난수 등 외부 의존성에 한해서만 GoogleMock으로 대체한다
   (`docs/SPEC.md` ADR-002 참고). Phase/기능 완료 커밋 초안에는 Red→Green→Refactor
   커밋(또는 그에 준하는 진행 이력)이 실제로 있었는지 자가 점검 항목으로 포함한다.
3. **코드 컨벤션**: `docs/conventions/coding-convention.md` 준수.
4. **커밋 컨벤션**: `docs/conventions/commit-convention.md`.
5. **Phase 진행**: `docs/PLAN.md` 순서를 따르고, Phase 범위를 넘는 선반영을 하지
   않는다. Phase 0(PoC 통합)을 건너뛰고 바로 개별 기능 구현으로 들어가지 않는다.
6. **데이터 계약 유지**: `data/samples.json`, `data/orders.json`의 필드명/타입은
   `docs/SPEC.md` 2절(도메인 모델)을 그대로 따른다 — Mission1 4개 PoC가 만든
   데이터/도구와의 상호운용성을 이 저장소에서도 유지하기 위함이다.

## 3. 커밋 승인 워크플로 (예외 없이 준수)

- Phase(또는 논리적 작업 단위) 완료 시 **바로 커밋하지 않는다.** Conventional
  Commits 형식의 커밋 메시지 초안을 사용자에게 제시하고 검토를 기다린다.
- 사용자가 "확인 내용 메시지"와 함께 커밋을 지시하면 아래 trailer를 커밋 메시지
  본문 맨 아래에 추가해서 커밋한다.

  ```
  Reviewed & Approved by : Soyo-Lee (확인 내용 메시지)
  ```

- 사용자의 명시적 지시 없이는 어떤 상황에서도 커밋하지 않는다.

## 4. Skill / Agent 활용 방침

- `test-driven-development`: **이 저장소에서는 선택이 아니라 필수다** (2절 참고).
  모든 기능 구현 착수 전에 반드시 이 skill을 먼저 실행해 Red 단계(실패하는
  테스트)부터 시작한다.
- `code-review`: Phase 완료 후, 커밋 메시지 초안 작성 전 변경분 자가 점검.
- `verify`: 콘솔 앱을 실제로 실행해 메뉴 흐름(시료 등록 → 주문 접수 → 승인/거절
  → 생산 → 출고 → 모니터링)이 데이터 파일에 정확히 반영되는지 확인할 때 사용
  (이 저장소의 핵심 검증 방법).
- **이 저장소 전용 SubAgent 5종** (`.claude/agents/*.md`, Phase/기능 단위 작업
  마다 사용):
  - `tdd-implementer` — 기능 구현 담당. `test-driven-development` skill을
    그대로 사용해 Red→Green→Refactor를 진행한다.
  - `code-reviewer` — 계층 책임 누수·코딩 컨벤션·TDD 이력·Mission1 이식
    정합성을 점검하는 읽기 전용 리뷰어.
  - `spec-check` — 코드/데이터가 `docs/SPEC.md`(도메인 모델·ADR·데이터 계약)와
    `docs/PLAN.md` Phase 완료 기준을 실제로 지키는지 점검하는 읽기 전용
    검증기.
  - `document-checker` — `CLAUDE.md`/`README.md`/`docs/PRD.md`/`docs/SPEC.md`/
    `docs/features/*.md`/`docs/PLAN.md`/`docs/conventions/*.md` 사이의 문서
    정합성만 점검하는 읽기 전용 검증기.
  - `orchestrator` — 위 4개를 필요한 순서로 실행하고 통합 보고서 + 커밋 메시지
    초안까지 만드는 총괄 Harness. Phase 완료 처리/전체 점검 요청 시 이것부터
    사용한다. **`git commit`은 이 agent도 실행하지 않는다** — 승인 워크플로(3절)
    는 SubAgent에도 예외 없이 적용된다.
- `Explore` subagent: Mission1 4개 PoC 저장소의 구조/코드를 폭넓게 훑어 통합
  대상 코드를 찾아야 할 때.

## 5. 빌드/의존성

- Visual Studio 2026 (v145 툴셋), C++20, 네이티브 `.slnx`/`.vcxproj`.
- vcpkg manifest 모드 — `gtest`(GoogleMock 포함), JSON 라이브러리(`docs/SPEC.md`
  ADR-003 참고 — `Mission1/DataPersistence`가 채택한 라이브러리를 이어받는다).
- 두 프로젝트: `SampleOrderSystem` (App), `SampleOrderSystem.Tests`
  (GoogleTest/GoogleMock). 구체적인 내부 계층 구조(Model/View/Controller 등)는
  `docs/PLAN.md` Phase 0에서 `Mission1/ConsoleMVC` 골격을 참고해 확정한다.
- 데이터 파일 위치: 실행 파일 기준 `data/samples.json`, `data/orders.json`
  (Mission1 4개 PoC와 동일 상대 경로 규칙).
- **한글 인코딩**: `.editorconfig`가 `.h`/`.cpp`는 BOM 포함 UTF-8을 강제한다. 추가로
  두 프로젝트 모두 `/utf-8` 컴파일러 옵션을 설정하고, `main()`에서
  `SetConsoleOutputCP(CP_UTF8)`/`SetConsoleCP(CP_UTF8)`을 호출한다 (근거:
  `docs/SPEC.md` ADR-006). Phase 0 완료 기준에 한글 메뉴/데이터 왕복 스모크
  테스트를 포함한다.

## 6. 금지 사항

- `using namespace std;`, C 스타일 캐스트, `NULL`, 전역 변수(constexpr 제외) 금지.
- Mission1 하위 4개 저장소(`../../Mission1/*`)의 파일을 직접 수정하지 않는다 —
  통합은 항상 "읽고 이 저장소에 다시 구현"하는 방식이다.
- 손상/누락 케이스 재현용 테스트 픽스처는 OS 임시 디렉터리에 런타임 생성하지 않고
  고정 파일(`test_data/` 등)로 커밋해서 쓴다.
- 사용자의 명시적 지시 없이 `git commit`을 실행하지 않는다 (3절 참고).
