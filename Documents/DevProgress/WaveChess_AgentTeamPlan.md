ㅏ# Wave Chess - Agent Team 구성 계획

**작성일**: 2026-03-28

**기반**: Claude Code Agent Teams (experimental, v2.1.32+)

---

## 1. 왜 Agent Team인가?

현재 Wave Chess 프로젝트의 남은 작업은 크게 **독립적인 모듈**로 나뉜다:
- 파동 시뮬레이션 (물리/수학)
- 파동 GA/AbilityTask (GAS 통합)
- 파동 비주얼 (VFX/액터)
- UI 시스템 (위젯)
- AI 시스템 (적 행동)
- 콘텐츠/블루프린트 (DataAsset, GE, GA)

이들은 **서로 다른 파일을 소유**하며 **병렬 작업이 가능**하다. Agent Teams는 이런 "서로 다른 모듈을 동시에 개발"하는 시나리오에 최적이다.

### Subagent vs Agent Team 비교 (이 프로젝트 기준)

| 기준 | Subagent | Agent Team |
|------|----------|------------|
| 파동 시뮬레이터 + GA 통합 | 순차적 결과 전달만 가능 | 팀원 간 직접 소통으로 인터페이스 협의 가능 |
| UI + 코어 로직 동시 개발 | 독립 작업이므로 subagent도 충분 | 팀이 더 효율적 (각자 파일 소유) |
| 코드 리뷰/검증 | 호출자에게 보고만 가능 | 리뷰어 팀원이 다른 팀원의 작업 직접 검토 가능 |

**결론**: 파동 시스템 구현은 여러 모듈 간 협조가 필요하므로 Agent Team이 적합.

---

## 2. 팀 구성 (Phase 1: 파동 시스템)

### 2.1 팀 구조

```
Lead (사용자 + Claude Code 메인 세션)
  ├── wave-physics    : 파동 물리 시뮬레이터 구현
  ├── wave-gas        : 파동 GA + AbilityTask + TurnManager 통합
  ├── wave-visual     : 파동 액터 + 비주얼 + 조준 UI
  └── code-reviewer   : 코드 리뷰 + 아키텍처 일관성 검증
```

**팀 규모**: 4명 (권장 범위 3~5명 내)

### 2.2 각 팀원 역할 상세

#### Teammate 1: `wave-physics` (파동 물리 시뮬레이터)
- **담당 파일**: `WaveChess/Wave/UCNWaveSimulator.h/cpp`, `WaveChess/Wave/CNWaveTypes.h` (확장)
- **역할**: 순수 로직 클래스로 파동의 물리적 이동을 시뮬레이션
- **구현 항목**:
  - 파동 스폰 위치 계산 (벽 위 랜덤 포인트)
  - 자유각도 직선 이동 시뮬레이션
  - 벽 반사 (입사각=반사각)
  - 유닛 굴절 (방향별 벽면 생성)
  - 평행 진입 관통 처리
  - 셀 단위 충돌 판정 (파동 경로선 ↔ 셀 영역 교차)
  - 히트 카운트 관리 (3회 소멸)
  - 동일 유닛 중복 히트
  - 순환 경로 감지 + 소멸
  - 벽 모서리 반사 (X,Y 모두 반전)
- **의존성**: ACNBoard (읽기 전용 - 좌표 변환, 셀 데이터)
- **출력**: `FCNWaveSimResult` (히트 기록 배열 + 궤적 포인트 배열)
- **모델**: Sonnet (수학/물리 계산에 충분)
- **Plan Approval**: 필요 (핵심 로직이므로 리드 승인 후 구현)

#### Teammate 2: `wave-gas` (GAS 통합)
- **담당 파일**:
  - `WaveChess/GAS/Abilities/UCNGameplayAbility_WaveAction.h/cpp` (신규)
  - `WaveChess/GAS/Tasks/UCNAbilityTask_WaitWaveAim.h/cpp` (신규)
  - `WaveChess/Turn/UCNTurnManager.h/cpp` (WavePhase 확장)
  - `WaveChess/Core/UCNWaveChessSubsystem.h/cpp` (Wave API 추가)
- **역할**: 파동 시뮬레이터를 GAS/턴 시스템에 통합
- **구현 항목**:
  - WaveAction GA: 스폰 → 조준 대기 → 발사 → 시뮬레이션 실행 → Queue 전달
  - WaitWaveAim AbilityTask: 360도 조준 입력 대기
  - TurnManager WavePhase 실제 구현 (스텁 제거)
  - Subsystem에 Wave 관련 API 추가
- **의존성**: wave-physics의 UCNWaveSimulator (인터페이스 필요)
- **모델**: Sonnet
- **Plan Approval**: 필요

#### Teammate 3: `wave-visual` (비주얼 + UI)
- **담당 파일**:
  - `WaveChess/Wave/ACNWaveProjectile.h/cpp` (신규)
  - `WaveChess/Wave/UCNWaveAimComponent.h/cpp` (신규)
  - `WaveChess/UI/UCNUW_WaveAim.h/cpp` (신규, 선택)
- **역할**: 파동의 시각적 표현 + 조준 UI
- **구현 항목**:
  - 파동 액터: 시뮬레이션 결과 궤적을 따라 이동하는 비주얼
  - 조준 위젯/컴포넌트: 스폰 위치에서 360도 각도 표시
  - 궤적 프리뷰 (조준 중 예측 경로 표시)
  - 히트 이펙트 (유닛 충돌 시)
  - 반사/굴절 이펙트
- **의존성**: wave-physics의 FCNWaveSimResult (궤적 데이터)
- **모델**: Sonnet
- **Plan Approval**: 선택 (비주얼은 반복 수정이 많으므로 자유도 부여)

#### Teammate 4: `code-reviewer` (리뷰어)
- **담당 파일**: 없음 (읽기 전용)
- **역할**: 다른 팀원의 구현 리뷰
- **검토 항목**:
  - 기존 코드 패턴/컨벤션 준수 (DAWN 헤더 스타일, 네이밍)
  - GAS 통합 일관성 (AbilitySet, GameplayEvent, SetByCaller 패턴)
  - 메모리 안전성 (UPROPERTY, weak reference)
  - GDD 준수 여부
  - 팀원 간 인터페이스 호환성
- **모델**: Sonnet
- **Plan Approval**: 불필요 (리뷰만 수행)

---

## 3. 태스크 설계

### 3.1 Phase 1 태스크 (파동 시스템)

```
Task 1: [wave-physics] 파동 시뮬레이터 코어 로직 설계 + 구현
  - CNWaveTypes.h 확장 (FCNWaveSimResult, FCNWaveTrajectoryPoint 등)
  - UCNWaveSimulator 클래스 구현
  - 단위 테스트 가능한 순수 로직 (액터 의존 없음)

Task 2: [wave-gas] WaveAction GA + AbilityTask 설계
  - UCNGameplayAbility_WaveAction 구현
  - UCNAbilityTask_WaitWaveAim 구현
  - blockedBy: Task 1 (시뮬레이터 인터페이스 필요)

Task 3: [wave-gas] TurnManager WavePhase 통합
  - AdvanceThroughWaveStubs() 제거
  - 실제 WavePhase 플로우 구현
  - blockedBy: Task 2

Task 4: [wave-visual] 파동 액터 + 기본 비주얼
  - ACNWaveProjectile 구현
  - 시뮬레이션 결과 궤적 재생
  - blockedBy: Task 1 (궤적 데이터 포맷 필요)

Task 5: [wave-visual] 조준 UI/입력 컴포넌트
  - UCNWaveAimComponent 구현
  - 360도 각도 조준 + 프리뷰
  - 독립적 (Task 1과 병렬 가능)

Task 6: [code-reviewer] Phase 1 전체 코드 리뷰
  - blockedBy: Task 1, 2, 3, 4, 5
```

### 3.2 태스크 의존성 다이어그램

```
Task 1 (wave-physics: 시뮬레이터)
  ├──→ Task 2 (wave-gas: GA + AbilityTask)
  │       └──→ Task 3 (wave-gas: TurnManager 통합)
  └──→ Task 4 (wave-visual: 파동 액터)

Task 5 (wave-visual: 조준 UI) ── 독립, 병렬 가능

Task 6 (code-reviewer: 리뷰) ── 모든 태스크 완료 후
```

### 3.3 병렬 실행 가능한 조합

| 시간대 | wave-physics | wave-gas | wave-visual | code-reviewer |
|--------|-------------|----------|-------------|---------------|
| T1 | Task 1 (시뮬레이터) | 대기 (Plan 작성) | Task 5 (조준 UI) | 기존 코드 분석 |
| T2 | Task 1 계속 | Task 2 (GA) | Task 5 계속 | 중간 리뷰 |
| T3 | 완료/지원 | Task 3 (TurnManager) | Task 4 (파동 액터) | 중간 리뷰 |
| T4 | - | 완료 | 완료 | Task 6 (최종 리뷰) |

**최대 병렬도**: T1에서 3개 태스크 동시 진행 가능

---

## 4. Phase 2 팀 구성 (콘텐츠 + AI)

Phase 1 완료 후 팀을 재구성:

```
Lead (사용자 + Claude Code 메인 세션)
  ├── content-designer  : 유닛 6종 설계 + DataAsset/BP 생성
  ├── ai-developer      : 적 AI 행동 로직 구현
  ├── ui-developer      : 게임 UI 확장 (HP바, 정보 패널, 결과 화면)
  └── code-reviewer     : 코드 리뷰 (재사용)
```

### Phase 2 태스크
```
Task A: [content-designer] 유닛 6종 기획 + 밸런싱
Task B: [content-designer] GE/GA 블루프린트 생성 (Python 자동화)
  - blockedBy: Task A
Task C: [ai-developer] 적 AI 기본 행동 로직
Task D: [ai-developer] 파동 발사 AI
  - blockedBy: Phase 1 완료
Task E: [ui-developer] 유닛 HP 바 + 스탯 표시
Task F: [ui-developer] 매치 결과 화면
```

**병렬**: Task A + Task C + Task E 동시 진행 가능

---

## 5. 실행 프롬프트 (복사하여 사용)

### 5.1 팀 생성 프롬프트

```
Wave Chess 프로젝트의 파동 시스템을 구현하기 위한 에이전트 팀을 생성해줘.

팀 구성:
1. wave-physics: 파동 물리 시뮬레이터 구현 (UCNWaveSimulator).
   순수 로직 클래스로 벽 반사, 유닛 굴절, 셀 충돌 판정, 히트 카운트, 순환 감지를 구현.
   담당 파일: WaveChess/Wave/UCNWaveSimulator.h/cpp, WaveChess/Wave/CNWaveTypes.h
   Plan approval 필요.

2. wave-gas: GAS 통합 담당.
   UCNGameplayAbility_WaveAction, UCNAbilityTask_WaitWaveAim 구현 및
   UCNTurnManager WavePhase 실제 구현.
   담당 파일: WaveChess/GAS/Abilities/, WaveChess/GAS/Tasks/, WaveChess/Turn/
   Plan approval 필요. wave-physics의 시뮬레이터 인터페이스가 정해진 후 시작.

3. wave-visual: 파동 비주얼 + 조준 UI.
   ACNWaveProjectile 액터와 UCNWaveAimComponent 구현.
   담당 파일: WaveChess/Wave/ACNWaveProjectile.h/cpp, WaveChess/Wave/UCNWaveAimComponent.h/cpp

4. code-reviewer: 코드 리뷰어.
   기존 코드 패턴(DAWN 헤더, GAS 컨벤션, CNUW_ 접두사)을 분석하고
   다른 팀원의 코드를 GDD 준수 여부와 함께 리뷰.

모든 팀원은 CLAUDE.md와 GDD_WaveChess.md를 참조해야 함.
Sonnet 모델 사용.
파일 충돌이 없도록 각 팀원은 자신의 담당 파일만 수정.
```

### 5.2 사전 준비 (팀 생성 전)

1. **환경 설정**: `settings.json`에 다음 추가
```json
{
  "env": {
    "CLAUDE_CODE_EXPERIMENTAL_AGENT_TEAMS": "1"
  }
}
```

2. **CLAUDE.md에 팀 가이드 추가** (선택):
```markdown
## Agent Team Guidelines
- 파일 충돌 방지: 각 팀원은 담당 파일만 수정
- GAS 패턴: AbilitySet, GameplayEvent, SetByCaller 패턴 준수
- 네이밍: CN 접두사, CNUW_ (UserWidget), UCN (UObject), ACN (Actor)
- 헤더 스타일: DAWN 한글 주석 가이드라인 준수
```

---

## 6. 리스크 및 대응

| 리스크 | 영향 | 대응 |
|--------|------|------|
| wave-physics의 시뮬레이터 인터페이스 지연 | wave-gas, wave-visual 차단 | 인터페이스(헤더)를 먼저 정의하고 구현은 후속 |
| 파일 충돌 | 동시 수정 시 오버라이트 | 담당 파일 엄격 분리, 공유 파일(CNWaveTypes.h)은 wave-physics가 먼저 정의 |
| 토큰 비용 과다 | 4 팀원 × 독립 컨텍스트 | Phase별로 팀 해산/재구성, 불필요한 broadcast 최소화 |
| 리뷰어가 구현 착수 | 역할 혼선 | 리뷰어는 읽기 전용, Plan approval로 통제 |

---

## 7. 대안: Subagent 기반 접근 (팀 없이)

Agent Teams가 실험적 기능이므로, 안정적인 대안도 고려:

### Subagent 순차 실행
```
1. [Subagent] 파동 시뮬레이터 설계 + 구현 (wave-physics)
2. [Subagent] WaveAction GA + TurnManager 통합 (wave-gas)
3. [Subagent] 파동 비주얼 + 조준 UI (wave-visual)
4. [Subagent] 코드 리뷰 (code-reviewer)
```

### Git Worktree 병렬
```
1. worktree-1: 파동 시뮬레이터 (독립 브랜치)
2. worktree-2: 조준 UI (독립 브랜치)
→ 각각 완료 후 메인에 머지
```

### 권장
- **Agent Team 사용 가능한 환경**: Phase 1 팀 구성 (4명) 권장
- **Agent Team 미지원 환경**: Subagent 순차 + wave-physics 먼저 → 나머지 병렬

---

## 부록: 전체 로드맵

```
현재 (2026-03-28)
  │
  ▼
Phase 1: 파동 시스템 [Agent Team - 4명]
  - 파동 시뮬레이터 (물리)
  - WaveAction GA + TurnManager 통합
  - 파동 비주얼 + 조준 UI
  - 코드 리뷰
  │
  ▼
Phase 2: 콘텐츠 + AI [Agent Team 재구성 - 4명]
  - 유닛 6종 설계 + DataAsset
  - 적 AI 행동 로직
  - 게임 UI 확장
  - 코드 리뷰
  │
  ▼
Phase 3: PvE + 폴리시 [단일 세션 또는 소규모 팀]
  - 스테이지 시스템
  - 난이도 곡선
  - VFX/연출
  - 최종 밸런싱
  │
  ▼
프로토타입 완성
```