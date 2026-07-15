# Feature: 모니터링

## 개요

주문/재고 현황을 담당자가 한눈에 파악할 수 있게 하는 화면. 원본 과제 PDF
18~19페이지 대응 기능. `Mission1/DataMonitor` PoC가 검증한 집계·판정 로직을
이 시스템에 통합해 재사용한다(`docs/PLAN.md` Phase 0 참고).

## 규칙 — 주문량 확인 (상태별 주문 현황)

- 대상 상태: `RESERVED`, `CONFIRMED`, `PRODUCING`, `RELEASED`.
- `REJECTED`는 정상 흐름 외 상태이므로 집계에서 제외한다.
- 각 상태별 건수를 집계해 표시한다.

## 규칙 — 재고량 확인 (시료별 재고 현황)

`data/samples.json`(재고)과 `data/orders.json`(미확정 수요)을 함께 읽어 시료별
재고 상태를 판정한다.

| 상태 | 조건 |
|---|---|
| 고갈 | `stockQty == 0` |
| 부족 | `stockQty > 0` 이고, 해당 시료의 미출고 수요(`RESERVED`+`CONFIRMED`+`PRODUCING` 상태 주문 수량 합) > `stockQty` |
| 여유 | 그 외 |

### 여유율(%) 계산식

- 고갈(`stockQty == 0`): 여유율 = `0.0`
- 그 외: 여유율 = `max(0, (stockQty - pendingDemandQty) / stockQty * 100)`
  - `pendingDemandQty`는 판정 규칙과 동일하게 `RESERVED`+`CONFIRMED`+`PRODUCING`
    상태 주문 수량의 합이다.
  - 결과는 항상 0~100 사이 값이다.
  - "부족" 상태(수요가 재고를 초과)에서는 원래 계산값이 음수가 되지만 `0`으로
    클램프한다.

## 표시 예시 (레이아웃은 자유, 아래는 원본 PDF 참고용)

```
[4] 모니터링   2026-07-15 09:32:15

상태별 주문 현황
RESERVED    3건
CONFIRMED   8건
PRODUCING   3건  ← 생산라인 대기
RELEASED   18건

재고 현황
시료명              재고     상태    잔여율
실리콘 웨이퍼-8인치   480 ea   여유    80%
GaN 에피택셜-4인치    220 ea   여유    44%
SiC 파워기판-6인치     30 ea   부족     6%
산화막 웨이퍼-SiO2      0 ea   고갈     0%
```

## Acceptance Criteria

- [x] 각 상태별 건수가 정확히 집계된다.
- [x] REJECTED 주문이 있어도 집계 합계에 포함되지 않는다.
- [x] 재고 0인 시료는 항상 "고갈"로 표시된다.
- [x] 재고는 있으나 미출고 수요를 못 채우는 시료는 "부족"으로 표시된다.
- [x] 그 외는 "여유"로 표시된다.
- [x] 데이터가 없거나 비어 있어도 예외 없이 "데이터 없음"/0건으로 표시된다.
- [x] 주문 접수/승인/거절/생산완료/출고 등으로 데이터가 바뀐 뒤 재조회하면
      최신 값이 반영된다.

(구현: `src/View/MonitoringView.h/.cpp`, `src/Controller/
MonitoringController.h/.cpp` — Phase 0에서 이식된 `Aggregator::
summarizeOrderStatus`/`Aggregator::evaluateStockStatus` 순수 로직을 그대로
재사용해 배선했다. 테스트: `tests/View/MonitoringViewTest.cpp`,
`tests/Controller/MonitoringControllerTest.cpp`. `MainMenuController` 배선은
`docs/PLAN.md` Phase 8 범위로 보류.)
