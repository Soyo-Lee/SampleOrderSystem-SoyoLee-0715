# SampleOrderSystem

반도체 시료 생산주문관리 시스템 — 가상 반도체 회사 "S-Semi"의 시료(Sample) 주문
접수부터 승인/거절, 생산, 출고, 모니터링까지 전체 업무 플로우를 다루는 콘솔
애플리케이션입니다. **미션2** 산출물이며, 미션1에서 검증된 4개 PoC를 통합해
구현합니다.

## 관련 저장소

| PoC 항목 | 저장소 | 역할 |
|---|---|---|
| MVC 스켈레톤 코드 | `Mission1/ConsoleMVC` | 이 저장소의 Model/View/Controller 계층 구조 참고 |
| 데이터 영속성 처리 | `Mission1/DataPersistence` | 이 저장소의 JSON CRUD 영속화 계층 참고 |
| 데이터 모니터링 Tool | `Mission1/DataMonitor` | 이 저장소의 모니터링 메뉴(집계/재고 판정) 참고 |
| Dummy 데이터 생성 Tool | `Mission1/DummyDataGenerator` | 개발/테스트용 더미 데이터 생성 참고 |
| 반도체 시료 생산주문관리 시스템 | 이 저장소 | 위 4개를 통합한 실제 시스템 |

이 저장소는 위 4개 PoC와 코드를 공유하지 않는 독립 Git 저장소입니다. 각 PoC가
검증한 설계(구조/로직)를 이 저장소 컨벤션에 맞게 다시 구현해 통합합니다
(`docs/SPEC.md` ADR-005 참고).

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

## 빌드 환경

- Visual Studio 2026 (v145), C++20, vcpkg manifest (`gtest`(GoogleMock 포함),
  JSON 라이브러리 — 구체적인 채택 라이브러리는 `docs/PLAN.md` Phase 0에서 확정)
- 솔루션/프로젝트 구성과 빌드·실행 명령은 Phase 0 완료 후 이 절에 추가될
  예정입니다.
