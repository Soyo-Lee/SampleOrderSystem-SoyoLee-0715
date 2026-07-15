# 자체 채점 — SampleOrderSystem (미션2)

> 이 문서는 요청받은 5개 채점 기준에 대해, 이 저장소의 실제 이력(커밋, 문서,
> 테스트)을 근거로 스스로 채점한 결과다. 항목당 20점, 총 100점 만점. 좋게만
> 보이도록 각색하지 않고 실제로 남아있는 개선 여지도 그대로 반영했다.

## 요약

| 항목 | 점수 | 한 줄 평 |
|---|---|---|
| 1. 문서 관리 (CLAUDE.md/PRD.md 등) | 17 / 20 | 문서 체계는 탄탄하지만 "구현 완료 vs 문서 반영"의 시차가 반복적으로 발생했다 |
| 2. Harness 도입 | 15 / 20 | 설계는 정교하나(SubAgent 5종 정의) 실제 실행 환경에서 그 설계대로 호출되지 않아 우회 방식을 썼다 |
| 3. Test | 19 / 20 | TDD Red-Green-Refactor가 전 Phase에서 실제로 지켜졌고 245개 테스트로 다층 커버 |
| 4. CleanCode | 16 / 20 | 자체 검토·리팩토링을 실행까지 했으나 발견된 이슈 중 일부(BOM 등)는 의도적으로 미해결 |
| 5. Commit 이력 | 14 / 20 | 컨벤션/트레일러는 준수했고 Phase 9 일부는 Red/Green/Refactor를 커밋으로 분리했지만, 대부분의 Phase는 여전히 하나로 합쳐져 있다 |
| **합계** | **81 / 100** | |

---

## 1. 문서 관리 (CLAUDE.md, PRD.md 등) — 17/20

**근거(잘된 점)**
- `CLAUDE.md`(프로젝트 정체/필수 규칙/커밋 승인 워크플로/Agent 활용 방침/빌드/금지 사항 6개 절), `docs/PRD.md`, `docs/SPEC.md`(도메인 모델+ADR, Mission1과 공유), `docs/PLAN.md`(Phase 0~9), `docs/features/*.md`(8개 기능 문서), `docs/conventions/*.md`(코드/커밋 컨벤션)까지 문서 계층이 명확히 분리되어 있고 상호 참조가 일관된다.
- 매 Phase 완료 시 `docs/PLAN.md`에 "완료: ..." 절을 구체적으로 남겼다(어떤 파일에 무엇을 구현했는지, 테스트 수, 회귀 결과까지) — 단순 체크박스가 아니라 근거를 남기는 방식.
- README.md에 Mission1 PoC 4종 요약 표(local+remote 주소), Git 정보(원격 저장소/브랜치 목록/커밋 컨벤션/클론 명령)를 추가해 저장소 진입점으로서의 완성도를 높였다.
- `docs/SPEC.md`가 Mission1 4개 저장소와 공유하는 문서라는 점을 인지하고, 사용자가 "여기에 실제 remote 주소를 넣어도 되냐"고 물었을 때 이 문서의 "원본과 동일하게 유지" 원칙을 근거로 **거절**했다 — 문서 관리 원칙을 상황에 따라 올바르게 적용한 사례.

**근거(감점 요인)**
- **문서-코드 동기화 시차가 최소 4회 반복 발생**: `docs/PLAN.md`는 완료로 갱신됐지만 `docs/features/*.md`의 Acceptance Criteria 체크박스는 갱신되지 않은 사례가 order-intake, order-approval-rejection, shipment-release 트랙에서 반복적으로 나타났다(document-checker 검증에서 매번 새로 발견됨 — 즉 "한 번 지적받고 다음부터는 안 그런" 학습이 트랙 간에 공유되지 않았다). 이는 Phase별로 서로 다른 worktree/세션이 독립적으로 작업한 구조적 특성이 원인이지만, 결과적으로 문서 관리 프로세스 자체의 반복 결함이다.
- `docs/features/shipment-release.md`에 "구현 시 결정"으로 열어둔 TODO 문구가 실제로는 이미 결정된 후에도 그대로 남아있던 사례(재고 차감 규칙, 출고 시각 기록 방식) — 결정이 내려진 시점과 문서 갱신 시점 사이의 지연.
- `README.md`의 `docs/features/` 목록에 `lazy-production-progress.md`가 한동안 누락되어 있었다(여러 worktree에서 반복 발견).

## 2. Harness 도입 — 15/20

**근거(잘된 점)**
- `.claude/agents/`에 `orchestrator`/`tdd-implementer`/`code-reviewer`/`spec-check`/`document-checker` 5종 SubAgent가 역할/절차/출력 형식까지 명확히 정의되어 있고, `CLAUDE.md` 4절에 활용 방침까지 문서화되어 있다 — 설계 자체는 상당히 정교하다.
- `.claude/skills/test-driven-development/SKILL.md`를 tdd-implementer가 항상 먼저 호출하도록 강제하는 구조도 명확하다.
- 병렬 Phase(2~7)를 git worktree로 분리해 독립 진행하고 순서대로 병합하는 실제 병렬 orchestration이 실행됐다(`docs/PLAN.md` "병렬 진행 가이드").

**근거(감점 요인)**
- **실제 세션 환경에서 커스텀 SubAgent 타입(`tdd-implementer` 등)이 `subagent_type`으로 호출 불가능**했다 — 설계된 5종 SubAgent 대신 매번 general-purpose 에이전트에게 해당 `.md` 정의 파일을 "진입점"으로 읽고 그 역할을 흉내내도록 지시하는 우회 방식을 썼다. Harness 설계와 실제 실행 메커니즘 사이의 괴리.
- 여러 백그라운드 에이전트의 지연/중복 알림(동일 task-id가 여러 번 재발화, 일부는 실제 상태와 다른 오래된 정보를 보고)이 반복돼, orchestrator 역할(이 세션)이 매번 실제 `git log`/`git status`로 별도 검증해야 했다 — harness의 상태 보고 신뢰도 자체에 보정이 필요했다.

## 3. Test — 19/20

**근거(잘된 점)**
- `CLAUDE.md` 2절이 TDD를 예외 없이 강제하며, 실제로 모든 Phase(2~9)에서 Red(실패 테스트 선작성, 컴파일/링크 실패 또는 런타임 실패로 직접 확인) → Green(최소 구현) → Refactor 순서가 각 세션에서 실행되고 `docs/PLAN.md`에 근거와 함께 기록됐다.
- 계층별 테스트 전략이 일관된다: Domain/Aggregator(순수 함수, mock 없음) / Repository(실제 파일 I/O, 임시 파일) / Controller(실제 Repository + `FakeConsoleIO`) / View(`FakeConsoleIO`만) — ADR-002가 요구하는 "외부 의존성만 대역, 순수 로직은 실제 객체" 원칙이 처음부터 끝까지 지켜졌다.
- 최종 245개 GoogleTest 전부 PASS, 회귀 없이 Phase 9 리팩토링까지 완주.
- 테스트만으로 그치지 않고 Phase 8에서 실제 `SampleOrderSystem.exe`를 빌드해 등록→접수→승인→생산(실제 시스템 시계로 lazy 재계산 자동 완료 확인)→출고(`releasedAt` 실제 타임스탬프 영속화 확인)→모니터링까지 전체 시나리오를 수동 E2E로 왕복 검증했다 — 단위 테스트가 놓칠 수 있는 배선 문제(main.cpp Composition Root)까지 실제로 잡아낸 사례.
- Lazy 재계산처럼 "프로그램 재시작 후 시간 경과" 같은 까다로운 시나리오도 순수 함수 테스트(`MultipleOrdersCompleteAtOnceAfterLongDowntimeInFifoOrder`)와 Repository 통합 테스트(`RunTransitionsLongPastOrderToConfirmedAndUpdatesStock`) 양쪽에서 모두 커버했다.

**근거(감점 요인)**
- 자동화된 End-to-End(전체 프로세스 스폰) 테스트는 없다 — Phase 8 검증은 수동으로만 수행되고 테스트 스위트에 편입되지 않았다(의도적 판단이었지만, 완전한 100점을 주기엔 자동 회귀망의 공백이다).
- 일부 방어적 분기(예: `malformed orderId` catch 분기, Y/N 재프롬프트의 극단적 케이스 일부)는 code-reviewer가 "테스트로 커버되지 않음"으로 지적한 채 남아 있다.

## 4. CleanCode — 16/20

**근거(잘된 점)**
- `docs/conventions/coding-convention.md`(K&R 중괄호, `#pragma once`, `static_cast`, DI, bool 긍정형 네이밍 등)가 신규 코드 전반에서 예외 없이 지켜졌다.
- `doc_temp/cleancode.md`를 클린코드 교안 1~2일차 기준으로 실제 작성해 70개 파일을 전수 검토했고, 발견된 항목 중 "가장 중요"로 분류된 것(메인 메뉴 미배선 - 최소 놀람 원칙 위반)을 실제로 해결까지 완료했다.
- `doc_temp/refactoring_check.md`(SOLID 5원칙 기준)에서 발견한 중복 코드 3종(정수 파싱 관용구 5회, 상태 필터 2회, `findSampleName` 2회)을 Phase 9에서 실제로 TDD(Red-Green-Refactor)로 리팩토링해 제거했고, 리팩토링 전후 245개 테스트가 그대로 통과함을 확인해 "외부 동작 유지"라는 리팩토링 정의 자체를 지켰다.
- 검토에서 발견했지만 의도적으로 보류한 항목(`Order::status` enum 승격, Repository Data Clumps 파라미터 객체화)에 대해 "왜 지금 안 하는지"에 대한 근거를 문서에 남겼다 — 무분별한 리팩토링(과설계)을 피한 판단.

**근거(감점 요인)**
- BOM(UTF-8 BOM) 누락이 저장소 전반(신규 `.cpp` 파일 다수)에 걸쳐 발견됐고, `.editorconfig`/ADR-006 규칙과 실제 코드가 계속 어긋난 상태로 남아 있다 — 매 Phase 검증마다 반복 지적됐지만 "저장소 전체 이슈"라는 이유로 한 번도 해결되지 않았다.
- Long Method(`OrderApprovalController::process()` 약 57줄), 120자 초과 라인 10개 파일, `showInsufficientStock`의 6개 매개변수 등 가독성 이슈는 발견만 하고 처리하지 않았다(Phase 9 범위에서 의도적으로 제외).
- Repository/Json 계층의 `PascalCase` 메서드명이 나머지 코드베이스의 `camelCase`와 불일치하는 문제(Mission1 이식분)는 근본적으로 해결되지 않았다.

## 5. Commit 이력 — 14/20

**근거(잘된 점)**
- 모든 정상 커밋이 `docs/conventions/commit-convention.md` 형식(type/scope/subject, Agent 활동 로그 주석 블록, `Reviewed & Approved by` 승인 트레일러)을 따랐다.
- `CLAUDE.md` 3절의 "사용자 명시적 승인 없이 커밋하지 않는다"는 원칙이 이 세션(메인 오케스트레이터) 차원에서는 예외 없이 지켜졌다 — 매 Phase 커밋 전 초안을 제시하고 사용자 확인 문구를 받아 트레일러에 반영했다.
- Phase별 병렬 브랜치(`feature/*`)를 하나씩 순서대로 fast-forward/`--no-ff` 병합하는 방식을 지켜(`docs/PLAN.md` "병렬 진행 가이드" 3~4항), octopus 병합 없이 충돌을 그때그때 수동 해결하며 진행했다.
- Mission1 4개 PoC 저장소, 그리고 이 저장소 모두 실제 GitHub remote에 push까지 완료해 커밋 이력이 실제로 원격에 보존됐다.
- **Phase 9의 정수 파싱/필터/시료명 조회 통합 작업은 `[test] Red`(실패 테스트만, 링크 오류로 RED 확인) → `[feature] Green`(최소 구현) → `[refactor] Refactor`(8개 호출부 교체) 3개 커밋으로 분리해, `feature/sample-management`에 이어 이 저장소에서 두 번째로 TDD 사이클이 커밋 단위로 그대로 드러나는 이력을 남겼다.

**근거(감점 요인)**
- **Red→Green→Refactor가 대부분의 Phase에서 커밋 단위로 분리되지 않았다**: Phase 2~8은 "Red 확인 → Green 구현 → Refactor"를 전부 마친 뒤 **하나의 커밋**으로 합쳐 병합됐다. `code-reviewer`가 매 Phase마다 "커밋 이력상 TDD 진행 순서를 git log로 직접 확인할 수 없다(WARN)"고 반복 지적한 것이 이를 뒷받침한다 — `feature/sample-management`와 Phase 9 정수 파싱 통합 두 트랙만 Red/Green/Refactor가 커밋으로 분리되어 있다.
- 커밋 메시지 본문이 매우 길고 정보 밀도가 높은 반면(Agent 활동 로그 포함), 그만큼 각 커밋이 다루는 변경 범위도 커서(예: Phase 8 커밋 하나가 main.cpp/6개 View-Controller 조립/vcxproj 2개/문서 갱신을 전부 포함) 세밀한 `git bisect`/`git blame` 활용성은 상대적으로 낮다.

---

## 총평

전반적으로 **테스트(3번)가 가장 강하고, 커밋 이력(5번)·Harness 도입(2번)이
상대적으로 약하다.** 5번은 대부분의 Phase에서 Red→Green→Refactor가 커밋
단위로 분리되지 않은 점이, 2번은 커스텀 SubAgent가 세션 환경에서 실제로는
호출되지 못해 우회 방식을 썼다는 점이 각각 근거다. 문서 관리(1번)와
CleanCode(4번)는 "발견하고 스스로 고친" 실적이 있어 중간 이상이지만, 반복된
동기화 지연과 의도적으로 남겨둔 미해결 항목들이 만점을 막는다.
