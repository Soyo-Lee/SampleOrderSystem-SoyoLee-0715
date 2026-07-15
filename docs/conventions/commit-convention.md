# Commit Convention

Git 커밋 메시지 작성 표준입니다. [Conventional Commits 1.0.0](https://www.conventionalcommits.org/) 규격을 따릅니다.

---

## 형식

```
[<type>] <scope>: <subject>

[body]

[footer]
```

### 예시

```
[feat]monitor: JSON 파일 실시간 감지 기능 추가

파일 시스템 변경 감지를 통해 data/ 디렉토리의 .json 파일이
변경될 때 자동으로 재로딩하도록 구현.

Refs: #12
```

---

## Type (필수)

| Type       | 설명                                      |
|------------|-------------------------------------------|
| `feature`     | 새로운 기능 추가                          |
| `fix`      | 버그 수정                                 |
| `refactor` | 기능 변경 없는 코드 구조 개선             |
| `style`    | 코드 포맷, 공백 등 (로직 변경 없음)       |
| `docs`     | 문서만 변경 (README, 주석 등)             |
| `test`     | 테스트 코드 추가 또는 수정                |
| `chore`    | 빌드 설정, 의존성, 프로젝트 설정 변경    |
| `perf`     | 성능 개선                                 |
| `ci`       | CI/CD 설정 변경                           |
| `revert`   | 이전 커밋 되돌리기                        |

---

## Scope (선택)

변경 영향 범위를 나타냅니다. 소문자로 작성합니다.

| Scope      | 설명                  |
|------------|-----------------------|
| `monitor`  | 모니터링 로직         |
| `parser`   | JSON 파서             |
| `ui`       | 콘솔 UI 렌더링        |
| `data`     | 샘플 데이터 파일      |
| `build`    | 빌드 설정 (vcxproj 등)|

---

## Subject (필수)

- 명령형 현재 시제 사용: "추가한다", "수정한다" (X) → "추가", "수정" (O)
- 첫 글자 대문자 금지
- 끝에 마침표(`.`) 금지
- 50자 이내로 작성
- 한국어 또는 영어 일관성 유지

---

## Body (선택)

- 제목과 빈 줄 한 줄로 구분
- **무엇을** 변경했는지보다 **왜** 변경했는지 설명
- 72자 이내 줄 바꿈

---

## Footer (선택)

```
Refs: #이슈번호          - 관련 이슈 참조
Closes: #이슈번호        - 이슈 종료
BREAKING CHANGE: 설명   - 하위 호환 깨지는 변경
Co-authored-by: 이름 <이메일>
```

### AI 작업 리뷰 승인 Trailer (프로젝트 규칙)

Claude Code 등 AI 에이전트가 작업한 커밋은, 사용자가 내용을 검토하고 커밋을
명시적으로 지시할 때만 아래 trailer를 본문 맨 아래에 추가합니다.

```
Reviewed & Approved by : Soyo-Lee (확인 내용 메시지)
```

- AI는 사용자의 명시적 커밋 지시 없이 스스로 이 trailer를 넣어 커밋하지 않습니다.
- `(확인 내용 메시지)`에는 사용자가 커밋 지시와 함께 전달한 확인 내용을 그대로
  옮깁니다.

### Agent 활동 로그 (SubAgent 5종 사용 시)

이 저장소는 `.claude/agents/*.md`에 정의된 SubAgent 5종
(`tdd-implementer`/`code-reviewer`/`spec-check`/`document-checker`/
`orchestrator`)을 쓴다. 이번 커밋에 실제로 관여한 SubAgent가 있으면, 커밋
메시지 본문과 Footer 사이(또는 Footer 바로 위)에 `#`으로 시작하는 주석 블록
형태로 어떤 Agent가 무엇을 했는지 남긴다 — `git commit`이 `#`로 시작하는 줄을
커밋 메시지에서 자동으로 제거하지 않도록 반드시 `-m`(또는 heredoc) 방식으로
메시지 전체를 그대로 전달한다(대화형 편집기에서만 `#` 줄이 제거되므로 문제
없음).

```
# Agent 활동 로그 (관여한 Agent만 기록, 관여하지 않았으면 이 블록 자체를 생략)
# - tdd-implementer: <무엇을 Red-Green-Refactor로 구현했는지 한 줄 요약>
# - code-reviewer: <STATUS(PASS/FAIL/WARN), 발견한 핵심 이슈 요약>
# - spec-check: <STATUS, 발견한 핵심 이슈 요약>
# - document-checker: <STATUS, 발견한 핵심 이슈 요약>
# - orchestrator: <위 4개를 어떤 순서로 실행했는지, 최종 판정>
```

- 이번 커밋이 SubAgent 위임 없이 메인 세션에서 직접 작성됐다면 이 블록을 넣지
  않거나 "해당 없음 — 메인 세션에서 직접 작성"으로 명시한다(관여하지 않은
  Agent를 지어내서 채우지 않는다).
- 여러 Agent가 관여했지만 일부만 실제로 실행됐다면(예: 문서만 바꿔서
  `code-reviewer`는 스킵) 실행된 것만 나열한다.

---

## Breaking Change

하위 호환을 깨는 변경은 반드시 명시합니다.

```
refactor(parser)!: JsonValue API 전면 개편

BREAKING CHANGE: get() → asObject(), at() → asArray()로 메서드명 변경.
기존 호출부 전체 수정 필요.
```

---

## 금지 사항

```
# 잘못된 예시
git commit -m "수정"                    # 내용 없음
git commit -m "Fix bug"               # type 없음
git commit -m "feat: 기능 추가했습니다." # 마침표, 과거형
git commit -m "FEAT: 기능 추가"         # 대문자 type
```

---

## 올바른 예시 모음

```
feat(ui): 상태별 색상 강조 표시 추가
fix(parser): 중첩 객체 파싱 오류 수정
docs(readme): 빌드 방법 설명 보완
chore(build): post-build 데이터 복사 이벤트 추가
refactor(monitor): 파일 스캔 로직 단순화
perf(ui): 화면 갱신 시 불필요한 clear 제거
```
