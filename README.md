# SampleOrderSystem

반도체 시료 생산주문관리 시스템 — 가상 반도체 회사 "S-Semi"의 시료(Sample) 주문
접수부터 승인/거절, 생산, 출고, 모니터링까지 전체 업무 플로우를 다루는 콘솔
애플리케이션입니다. **미션2** 산출물이며, 미션1에서 검증된 4개 PoC를 통합해
구현합니다.

## 관련 저장소 (Mission1 — PoC 4종)

미션2(이 저장소)는 미션1에서 먼저 검증한 4가지 기술 요소를 이 저장소 컨벤션에
맞게 다시 구현해 통합합니다(코드를 참조/공유하지 않고, "검증된 설계를 읽고
다시 구현"하는 방식 — `docs/SPEC.md` ADR-005 참고).

| PoC 항목 | 저장소 (local / remote) | 핵심 검증 내용 | 이 저장소로의 이식 |
|---|---|---|---|
| MVC 스켈레톤 코드 | `Mission1/ConsoleMVC`<br>https://github.com/Soyo-Lee/ConsoleMVC-SoyoLee-0715 | 콘솔 입출력 추상화(`IConsoleIO`) + "표시→입력→처리" 메뉴 루프 골격 | `View::IConsoleIO`/`ConsoleIO`, `MainMenuView`/`MainMenuController` 구조로 이식(Phase 0) |
| 데이터 영속성 처리 | `Mission1/DataPersistence`<br>https://github.com/Soyo-Lee/DataPersistence-SoyoLee-0715 | 자체 JSON 파서/라이터 + 파일 기반 CRUD 저장소(`JsonFileRepository`) | `src/Repository/Json/`, `SampleRepository`/`OrderRepository`로 그대로 이식(Phase 0~1) |
| 데이터 모니터링 Tool | `Mission1/DataMonitor`<br>https://github.com/Soyo-Lee/DataMonitor-SoyoLee-0715 | 상태별 주문 집계, 재고 여유/부족/고갈 판정 + 여유율 계산(순수 함수) | `src/Aggregator/OrderStatusSummary`/`StockStatus`로 이식, `MonitoringController`/`View`로 배선(Phase 0, 7) |
| Dummy 데이터 생성 Tool | `Mission1/DummyDataGenerator`<br>https://github.com/Soyo-Lee/DummyDataGenerator-SoyoLee-0715 | 시드 기반 랜덤 시료/주문 생성기(독립 CLI) | 정식 메뉴로는 반입하지 않음 — 예시 데이터(`data/*.json`)의 필드 형식만 참고(Phase 0 결정) |
| 반도체 시료 생산주문관리 시스템 | 이 저장소<br>https://github.com/Soyo-Lee/SampleOrderSystem-SoyoLee-0715 | 위 4개 PoC를 통합한 실제 제출물(Phase 0~8) | — |

각 PoC의 상세 설계/ADR은 `docs/SPEC.md`(4개 저장소 공통 상위 설계 문서)와
`docs/PLAN.md` Phase 0 절에 정리되어 있습니다.

## 목표

- 시료 등록/조회/검색, 주문 접수, 주문 승인(재고 충분/부족 자동 분기)·거절,
  생산 라인(FIFO 큐, 실 생산량 계산), 출고 처리, 모니터링(상태별 집계·재고
  현황)까지 전체 업무 플로우를 콘솔에서 끊김 없이 수행한다.
- Mission1에서 검증된 MVC 골격/JSON 영속화/모니터링 로직/더미 데이터 생성 기법을
  실제 제품 코드에 재사용한다.
- Agentic Engineering 원칙(문서 우선, Phase별 진행, Unit Test 필수, 커밋 승인
  워크플로)을 그대로 적용한다.

## 문서

- [`docs/PRD.md`](./docs/PRD.md) — 사용자 요구사항 (기술 언급 없음)
- [`docs/features/`](./docs/features/) — 기능별 상세 Acceptance Criteria
  - [`main-menu.md`](./docs/features/main-menu.md)
  - [`sample-management.md`](./docs/features/sample-management.md)
  - [`order-intake.md`](./docs/features/order-intake.md)
  - [`order-approval-rejection.md`](./docs/features/order-approval-rejection.md)
  - [`production-line.md`](./docs/features/production-line.md)
  - [`lazy-production-progress.md`](./docs/features/lazy-production-progress.md)
  - [`shipment-release.md`](./docs/features/shipment-release.md)
  - [`monitoring.md`](./docs/features/monitoring.md)
- [`docs/SPEC.md`](./docs/SPEC.md) — Mission1 공유 상위 설계 문서(도메인 모델, ADR)
- [`docs/PLAN.md`](./docs/PLAN.md) — Phase별 개발 계획 (Phase 0: PoC 통합 포함)
- [`docs/conventions/`](./docs/conventions/) — 코드/커밋 컨벤션
- [`CLAUDE.md`](./CLAUDE.md) — Claude Code 저장소 규칙

## Git 정보

- **원격 저장소**: https://github.com/Soyo-Lee/SampleOrderSystem-SoyoLee-0715
- **기본 브랜치**: `master` — Phase 0~8이 순서대로 병합되어 있다.
- **Phase별 병렬 트랙 브랜치** (`docs/PLAN.md` "병렬 진행 가이드" 참고, 모두
  `master`에 이미 병합 완료 — 각 Phase의 독립적인 구현 이력을 보고 싶을 때
  참고):
  - `feature/sample-management` (Phase 2 — 시료 관리)
  - `feature/order-intake` (Phase 3 — 시료 주문 접수)
  - `feature/approval-rejection` (Phase 4 — 주문 승인/거절)
  - `feature/production-line` (Phase 5 — 생산 라인 + Lazy 재계산)
  - `feature/shipment-release` (Phase 6 — 출고 처리 + `releasedAt` 영속화)
  - `feature/monitoring` (Phase 7 — 모니터링 통합)
- **커밋 컨벤션**: `docs/conventions/commit-convention.md`(Conventional
  Commits + 사용자 승인 트레일러 `Reviewed & Approved by`).
- **클론**:
  ```
  git clone https://github.com/Soyo-Lee/SampleOrderSystem-SoyoLee-0715.git
  ```

## 빌드 환경

- Visual Studio 2026 (v145), C++20, vcpkg manifest (`gtest`(GoogleMock 포함),
  JSON 라이브러리 — 구체적인 채택 라이브러리는 `docs/PLAN.md` Phase 0에서 확정)
- 솔루션/프로젝트 구성과 빌드·실행 명령은 Phase 0 완료 후 이 절에 추가될
  예정입니다.
