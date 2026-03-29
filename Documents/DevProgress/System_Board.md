# System_Board - 보드 시스템 기술 문서

## 시스템 개요

6행 3열 그리드 기반 웨이브 체스 보드를 생성하고, 셀별 점유/하이라이트/좌표 변환을 관리하는 액터 시스템.

---

## 소스 파일

| 파일 | 경로 | 역할 |
|------|------|------|
| CNBoardTypes.h | Source/CN/WaveChess/Board/ | Enum, 구조체 정의 (좌표, 셀 데이터, 보드 설정) |
| ACNBoard.h | Source/CN/WaveChess/Board/ | 보드 액터 클래스 선언 |
| ACNBoard.cpp | Source/CN/WaveChess/Board/ | 보드 액터 구현 |

---

## 데이터 구조

### ECNTerrainType (Enum)

셀 지형 타입. 현재 Normal만 존재하며 향후 확장 가능.

| 값 | 설명 |
|----|------|
| Normal | 일반 지형 |

### ECNHighlightType (Enum)

셀 하이라이트 상태. 타일의 DynamicMaterial 색상을 결정한다.

| 값 | 설명 |
|----|------|
| None | 하이라이트 없음 (기본 타일 색) |
| Selected | 선택된 셀 |
| Movable | 이동 가능한 셀 |
| Danger | 위험/공격 범위 셀 |

### FCNGridCoord (Struct)

그리드 좌표를 표현하는 구조체. TMap 키로 사용 가능 (GetTypeHash 지원).

| 필드 | 타입 | 기본값 | 용도 |
|------|------|--------|------|
| Row | int32 | 0 | 행 인덱스 (0~5) |
| Col | int32 | 0 | 열 인덱스 (0~2) |

| 메서드 | 반환 | 설명 |
|--------|------|------|
| ToIndex(NumCols) | int32 | Row * NumCols + Col 선형 인덱스 변환 |
| FromIndex(Index, NumCols) | FCNGridCoord | 선형 인덱스에서 좌표 복원 (static) |
| ToString() | FString | "(Row, Col)" 형식 문자열 |
| operator== / operator!= | bool | Row, Col 동일 여부 비교 |

### FCNCellData (Struct)

개별 셀의 전체 상태를 보유하는 구조체.

| 필드 | 타입 | 기본값 | 용도 |
|------|------|--------|------|
| Coord | FCNGridCoord | (0,0) | 이 셀의 그리드 좌표 |
| TerrainType | ECNTerrainType | Normal | 지형 타입 |
| bPassable | bool | true | 통행 가능 여부 |
| Occupant | TObjectPtr of AActor | nullptr | 점유 중인 유닛 |
| HighlightType | ECNHighlightType | None | 현재 하이라이트 상태 |
| MeshComp | TObjectPtr of UStaticMeshComponent | nullptr | 타일 메시 컴포넌트 (ACNBoard에서 생성) |
| DynMaterial | TObjectPtr of UMaterialInstanceDynamic | nullptr | 다이나믹 머티리얼 (하이라이트 색상 제어) |

| 메서드 | 반환 | 설명 |
|--------|------|------|
| IsOccupied() | bool | Occupant != nullptr |
| IsMovable() | bool | bPassable && !IsOccupied() -- 통행 가능하고 미점유 |

### FCNBoardConfig (Struct)

보드 전체 설정. ACNBoard::BoardConfig로 에디터에서 편집 가능.

| 필드 | 타입 | 기본값 | 용도 |
|------|------|--------|------|
| NumRows | int32 | 6 | 행 수 (ClampMin=1) |
| NumCols | int32 | 3 | 열 수 (ClampMin=1) |
| CellSize | float | 100.0 | 셀 크기 cm (ClampMin=10.0) |
| CellOffset | FVector2D | (0, 0) | 셀 간 간격 오프셋 (X=열 방향, Y=행 방향) cm |
| WallMargin | float | 20.0 | 보드-벽 사이 간격 cm (ClampMin=0.0) |
| WallThickness | float | 10.0 | 벽 두께 cm (ClampMin=1.0) |
| WallHeight | float | 50.0 | 벽 높이 cm (ClampMin=1.0) |

| 메서드 | 반환 | 설명 |
|--------|------|------|
| GetTotalCells() | int32 | NumRows * NumCols (기본값 18) |
| GetBoardExtent() | FVector2D | 보드 전체 크기 (Width, Height) cm. 셀 간 오프셋 포함 |

GetBoardExtent 계산식:

    Width  = NumCols * CellSize + (NumCols - 1) * CellOffset.X
    Height = NumRows * CellSize + (NumRows - 1) * CellOffset.Y

---

## 클래스 구조: ACNBoard

AActor를 상속하며, Tick 비활성화 (PrimaryActorTick.bCanEverTick = false).

### 컴포넌트 구성

| 컴포넌트 | 타입 | 부착 | 용도 |
|----------|------|------|------|
| SceneRoot | USceneComponent | RootComponent | 루트 씬 컴포넌트 |
| WallISM | UInstancedStaticMeshComponent | SceneRoot | 벽 4면 인스턴스 (ISM) |
| 셀별 MeshComp | UStaticMeshComponent (동적 생성) | SceneRoot | 타일당 개별 메시 (InitializeCells에서 생성) |

### 런타임 상태

| 변수 | 타입 | 용도 |
|------|------|------|
| Cells | TArray of FCNCellData | 셀 데이터 배열. 인덱스 = Row * NumCols + Col |

---

## 보드 빌드 과정 (BuildBoard)

BeginPlay()에서 자동 호출. CallInEditor로 에디터에서도 수동 호출 가능.

### 단계별 흐름

    BuildBoard()
      +-- 1. InitializeCells()
      |     +-- 기존 셀 메시 컴포넌트 전부 Destroy
      |     +-- Cells 배열 비우고 Reserve(NumRows * NumCols)
      |     +-- Row/Col 이중 루프:
      |           +-- FCNCellData 생성 (좌표 설정)
      |           +-- UStaticMeshComponent 동적 생성 ("Tile_Row_Col")
      |           +-- TileMesh 할당
      |           +-- 로컬 위치 설정 (CoordToLocalPosition)
      |           +-- 스케일 설정 (CellSize / 100.0)
      |           +-- 충돌 설정 (QueryOnly, Visibility만 Block)
      |           +-- DynamicMaterialInstance 생성 ("Color" 파라미터 = None 색상)
      |           +-- Cells 배열에 추가
      |
      +-- 2. InitializeWalls()
      |     +-- WallISM 인스턴스 전부 Clear
      |     +-- WallMesh, WallMaterial 설정
      |     +-- 보드 크기(BoardExtent) 기반으로 4면 벽 위치/스케일 계산
      |     +-- South/North/West/East 4개 인스턴스 AddInstance
      |     +-- MarkRenderStateDirty
      |
      +-- 3. 로그 출력 (행, 열, 셀 수)

---

## 좌표 시스템

### 좌표 축 매핑

| 그리드 | 언리얼 로컬 축 | 방향 |
|--------|----------------|------|
| Col (열) | X축 | 왼쪽 -> 오른쪽 |
| Row (행) | Y축 | 아래 -> 위 (남 -> 북) |

### CoordToLocalPosition (내부)

셀 좌표를 액터 로컬 공간의 셀 중심 위치로 변환.

    X = Col * (CellSize + CellOffset.X) + CellSize/2
    Y = Row * (CellSize + CellOffset.Y) + CellSize/2
    Z = 0.0

원점(0,0) 셀의 중심은 (CellSize/2, CellSize/2, 0).

### GridToWorld

그리드 좌표를 월드 좌표로 변환.

    CoordToLocalPosition(Coord) -> GetActorTransform().TransformPosition()

### WorldToGrid

월드 좌표를 그리드 좌표로 역변환. 보드 범위 밖이면 (-1, -1) 반환.

    GetActorTransform().InverseTransformPosition(WorldPos) -> 로컬 좌표
    Col = Floor(LocalX / (CellSize + CellOffset.X))
    Row = Floor(LocalY / (CellSize + CellOffset.Y))
    IsValidCoord 검증 -> 실패 시 (-1, -1)

### CoordToIndex / IndexToCoord

| 함수 | 계산 |
|------|------|
| CoordToIndex(Coord) | Row * NumCols + Col |
| IndexToCoord(Index) | Row = Index / NumCols, Col = Index % NumCols |

### IsValidCoord

    Row >= 0 && Row < NumRows && Col >= 0 && Col < NumCols

---

## 점유 관리

| API | 반환 | 동작 |
|-----|------|------|
| SetOccupant(Coord, Actor) | bool | 셀에 유닛 배치. 유효하지 않은 좌표면 false + Error 로그. 이미 점유 중이면 Warning 로그 후 덮어씀 |
| ClearOccupant(Coord) | void | Occupant = nullptr. 유효하지 않은 좌표면 Error 로그 |
| IsOccupied(Coord) | bool | Occupant != nullptr |
| GetOccupant(Coord) | AActor* | 점유 유닛 반환. 없으면 nullptr |

---

## 하이라이트 시스템

DynamicMaterialInstance의 "Color" Vector 파라미터를 변경하여 타일 색상을 제어.

### 하이라이트 색상 기본값

| 타입 | 색상 (RGBA) | 시각적 |
|------|-------------|--------|
| None | (0.15, 0.15, 0.15, 1.0) | 어두운 회색 (기본 타일) |
| Selected | (0.2, 0.5, 1.0, 1.0) | 파란색 (유닛 선택) |
| Movable | (0.2, 0.9, 0.3, 1.0) | 초록색 (이동 가능) |
| Danger | (1.0, 0.2, 0.2, 1.0) | 빨간색 (위험 범위) |

모든 색상은 에디터에서 EditAnywhere로 커스터마이징 가능 (Category: CN|Visual|Highlight).

### API

| 함수 | 동작 |
|------|------|
| SetCellHighlight(Coord, Type) | 단일 셀 하이라이트 설정. 유효하지 않은 좌표면 Error 로그 |
| SetCellHighlightBatch(Coords, Type) | 복수 셀 일괄 하이라이트. 유효하지 않은 좌표는 무시 (로그 없음) |
| ClearAllHighlights() | 전체 셀을 None으로 초기화. 이미 None인 셀은 건너뜀 (불필요한 머티리얼 업데이트 방지) |

### 내부 흐름

    SetCellHighlight(Coord, Type)
      -> Cell.HighlightType = Type
      -> ApplyHighlight(Cell)
           -> GetHighlightColor(Type) -> FLinearColor
           -> DynMaterial->SetVectorParameterValue("Color", Color)

---

## 벽 시스템

UInstancedStaticMeshComponent (WallISM)으로 4면 벽을 렌더링. 개별 커스터마이징이 불필요하므로 ISM 사용.

### 충돌 설정

- QueryAndPhysics 활성화
- 모든 채널 Block

### 벽 배치 계산

보드 전체 크기(BoardExtent)를 기준으로 마진, 두께를 적용하여 위치와 스케일 계산.

| 벽 | 위치 | 스케일 (X, Y, Z) |
|----|------|-------------------|
| South (Y-) | (CenterX, -Margin - HalfThickness, Height/2) | (HorizontalLen/100, Thickness/100, Height/100) |
| North (Y+) | (CenterX, ExtentY + Margin + HalfThickness, Height/2) | (HorizontalLen/100, Thickness/100, Height/100) |
| West (X-) | (-Margin - HalfThickness, CenterY, Height/2) | (Thickness/100, VerticalLen/100, Height/100) |
| East (X+) | (ExtentX + Margin + HalfThickness, CenterY, Height/2) | (Thickness/100, VerticalLen/100, Height/100) |

    HorizontalLength = BoardExtent.X + 2 * (Margin + Thickness)
    VerticalLength   = BoardExtent.Y + 2 * (Margin + Thickness)
    CenterX = BoardExtent.X / 2
    CenterY = BoardExtent.Y / 2

수평 벽(South/North)은 수직 벽의 두께까지 포함하는 길이로, 모서리 틈새 없이 보드를 완전히 감싼다.

---

## 인접 좌표 (GetAdjacentCoords)

4방향(상/하/좌/우) 인접 좌표를 반환. 보드 범위 밖 좌표는 제외.

    DeltaRow = { -1, +1,  0,  0 }
    DeltaCol = {  0,  0, -1, +1 }

반환 배열은 최대 4개. 모서리 셀은 2개, 가장자리 셀은 3개, 내부 셀은 4개.

---

## 메시/머티리얼 구성

### 타일 (셀별 개별 StaticMeshComponent)

| 설정 | 값 |
|------|-----|
| 메시 | TileMesh (에디터 설정) |
| 머티리얼 | TileMaterial 기반 UMaterialInstanceDynamic 생성 |
| 머티리얼 요구사항 | Vector Parameter "Color" 필수 |
| 스케일 | CellSize / 100.0 (3축 균일) |
| 충돌 | QueryOnly, Visibility 채널만 Block (레이트레이스 클릭 감지용) |

ISM이 아닌 개별 StaticMeshComponent를 사용하는 이유: 셀마다 독립적인 DynamicMaterialInstance가 필요 (하이라이트 색상 개별 제어).

### 벽 (ISM)

| 설정 | 값 |
|------|-----|
| 메시 | WallMesh (에디터 설정) |
| 머티리얼 | WallMaterial (에디터 설정, 정적) |
| 인스턴스 수 | 4 (South, North, West, East) |
| CustomDataFloats | 0 (개별 데이터 불필요) |
| 충돌 | QueryAndPhysics, 전 채널 Block |

---

## 설정 가능한 파라미터

### Config (Category: CN|Config)

FCNBoardConfig BoardConfig -- 보드 구조 및 벽 치수. 위 데이터 구조 섹션 참고.

### Visual (Category: CN|Visual)

| 프로퍼티 | 타입 | 용도 |
|----------|------|------|
| TileMesh | UStaticMesh* | 타일 메시 |
| TileMaterial | UMaterialInterface* | 타일 베이스 머티리얼 ("Color" Vector Parameter 필요) |
| WallMesh | UStaticMesh* | 벽 메시 |
| WallMaterial | UMaterialInterface* | 벽 머티리얼 |

### Visual - Highlight (Category: CN|Visual|Highlight)

| 프로퍼티 | 타입 | 기본값 | 용도 |
|----------|------|--------|------|
| HighlightColor_None | FLinearColor | (0.15, 0.15, 0.15, 1.0) | 기본 타일 색 |
| HighlightColor_Selected | FLinearColor | (0.2, 0.5, 1.0, 1.0) | 선택 하이라이트 |
| HighlightColor_Movable | FLinearColor | (0.2, 0.9, 0.3, 1.0) | 이동 가능 하이라이트 |
| HighlightColor_Danger | FLinearColor | (1.0, 0.2, 0.2, 1.0) | 위험 하이라이트 |

---

## GDD 4장과의 매핑

GDD 문서: Documents/GameDesign/GDD_WaveChess.md -- 4. 보드 구조

| GDD 기획 | 구현 | 비고 |
|----------|------|------|
| **4.1** 6행 x 3열 = 18칸 | FCNBoardConfig::NumRows=6, NumCols=3 | 기본값으로 정확히 매핑 |
| **4.1** 보드 바깥에 벽 존재 | InitializeWalls() -- ISM 4면 벽 | 구현 완료 |
| **4.1** 보드와 벽 사이 약간의 공간 | FCNBoardConfig::WallMargin=20.0 cm | 에디터 조절 가능 |
| **4.1** 3D 탑다운 뷰 | 보드 시스템 자체는 뷰 비종속. 카메라가 별도 담당 | 보드는 XY 평면에 배치 |
| **4.2** 보드 레이아웃 (적/중립/아군) | 셀 자체에 진영 구분 없음. Occupant로 유닛 배치하여 구분 | 진영 구분은 유닛 배치 로직이 담당 |
| **4.3** 좌표 (행, 열) | FCNGridCoord(Row, Col) | GDD는 1-based, 코드는 0-based |
| **4.4** 진영 구분 (적 행1-2, 중립 행3-4, 아군 행5-6) | 보드 레벨에서는 미구분. 배치 시스템에서 처리 | SetOccupant로 유닛 배치 |

### GDD 좌표와 코드 좌표 대응

| GDD 좌표 (1-based) | 코드 좌표 (0-based) | 진영 |
|---------------------|---------------------|------|
| (1,1) ~ (1,3) | (0,0) ~ (0,2) | 적 진영 |
| (2,1) ~ (2,3) | (1,0) ~ (1,2) | 적 진영 |
| (3,1) ~ (3,3) | (2,0) ~ (2,2) | 중립 지대 |
| (4,1) ~ (4,3) | (3,0) ~ (3,2) | 중립 지대 |
| (5,1) ~ (5,3) | (4,0) ~ (4,2) | 아군 진영 |
| (6,1) ~ (6,3) | (5,0) ~ (5,2) | 아군 진영 |

---

## 미구현/향후 확장 포인트

| 항목 | 현재 상태 | 비고 |
|------|-----------|------|
| ECNTerrainType | Normal만 존재 | 특수 지형 추가 시 확장 |
| 진영 구분 | 보드 레벨 미구분 | 배치/턴 시스템에서 처리 |
| 파동 반사 (GDD 9장) | 벽 물리 존재, 반사 로직 미구현 | 파동 시스템에서 구현 예정 |
| 셀별 지형 효과 | TerrainType 필드만 존재, 효과 로직 없음 | 지형 시스템 추가 시 활용 |
