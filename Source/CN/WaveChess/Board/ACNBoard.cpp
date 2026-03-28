// Copyright CN Project. All Rights Reserved.

#include "WaveChess/Board/ACNBoard.h"

#include "Components/InstancedStaticMeshComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "GLSMacroses.h"

DEFINE_LOG_CATEGORY_STATIC(LogCNBoard, Log, All);

ACNBoard::ACNBoard()
{
	PrimaryActorTick.bCanEverTick = false;

	SceneRoot = CreateDefaultSubobject<USceneComponent>(TEXT("SceneRoot"));
	RootComponent = SceneRoot;

	// 벽만 ISM 유지 (4 인스턴스, 개별 커스터마이징 불필요)
	WallISM = CreateDefaultSubobject<UInstancedStaticMeshComponent>(TEXT("WallISM"));
	WallISM->SetupAttachment(RootComponent);
	WallISM->NumCustomDataFloats = 0;
	WallISM->SetCollisionEnabled(ECollisionEnabled::QueryAndPhysics);
	WallISM->SetCollisionResponseToAllChannels(ECR_Block);
}

void ACNBoard::BeginPlay()
{
	Super::BeginPlay();
	BuildBoard();
}

/*--------------------------------------------
	보드 생성
--------------------------------------------*/

void ACNBoard::BuildBoard()
{
	InitializeCells();
	InitializeWalls();

	GLS_LOG(LogCNBoard, Display, TEXT("[ACNBoard] 보드 생성 완료 - %d행 %d열, 셀 %d개"),
		BoardConfig.NumRows, BoardConfig.NumCols, Cells.Num());
}

/*--------------------------------------------
	좌표 변환
--------------------------------------------*/

FVector ACNBoard::GridToWorld(const FCNGridCoord& Coord) const
{
	const FVector LocalPos = CoordToLocalPosition(Coord);
	return GetActorTransform().TransformPosition(LocalPos);
}

FCNGridCoord ACNBoard::WorldToGrid(const FVector& WorldPos) const
{
	const FVector LocalPos = GetActorTransform().InverseTransformPosition(WorldPos);
	const float CellSize = BoardConfig.CellSize;
	const FVector2D& Offset = BoardConfig.CellOffset;

	const float StepX = CellSize + Offset.X;
	const float StepY = CellSize + Offset.Y;

	const int32 Col = FMath::FloorToInt32(LocalPos.X / StepX);
	const int32 Row = FMath::FloorToInt32(LocalPos.Y / StepY);

	FCNGridCoord Result(Row, Col);
	if (!IsValidCoord(Result))
	{
		return FCNGridCoord(-1, -1);
	}
	return Result;
}

int32 ACNBoard::CoordToIndex(const FCNGridCoord& Coord) const
{
	return Coord.ToIndex(BoardConfig.NumCols);
}

FCNGridCoord ACNBoard::IndexToCoord(int32 Index) const
{
	return FCNGridCoord::FromIndex(Index, BoardConfig.NumCols);
}

bool ACNBoard::IsValidCoord(const FCNGridCoord& Coord) const
{
	return Coord.Row >= 0 && Coord.Row < BoardConfig.NumRows
		&& Coord.Col >= 0 && Coord.Col < BoardConfig.NumCols;
}

/*--------------------------------------------
	셀 접근
--------------------------------------------*/

const FCNCellData* ACNBoard::GetCellData(const FCNGridCoord& Coord) const
{
	if (!IsValidCoord(Coord))
	{
		return nullptr;
	}
	return &Cells[CoordToIndex(Coord)];
}

FCNCellData* ACNBoard::GetCellDataMutable(const FCNGridCoord& Coord)
{
	if (!IsValidCoord(Coord))
	{
		return nullptr;
	}
	return &Cells[CoordToIndex(Coord)];
}

TArray<FCNGridCoord> ACNBoard::GetAdjacentCoords(const FCNGridCoord& Coord) const
{
	TArray<FCNGridCoord> Result;
	Result.Reserve(4);

	constexpr int32 DeltaRow[] = { -1, 1, 0, 0 };
	constexpr int32 DeltaCol[] = { 0, 0, -1, 1 };

	for (int32 i = 0; i < 4; ++i)
	{
		FCNGridCoord Adjacent(Coord.Row + DeltaRow[i], Coord.Col + DeltaCol[i]);
		if (IsValidCoord(Adjacent))
		{
			Result.Add(Adjacent);
		}
	}
	return Result;
}

/*--------------------------------------------
	점유
--------------------------------------------*/

bool ACNBoard::SetOccupant(const FCNGridCoord& Coord, AActor* NewOccupant)
{
	FCNCellData* Cell = GetCellDataMutable(Coord);
	if (!Cell)
	{
		GLS_LOG(LogCNBoard, Error, TEXT("[ACNBoard] SetOccupant 실패 - 유효하지 않은 좌표 %s"), *Coord.ToString());
		return false;
	}

	if (Cell->IsOccupied())
	{
		GLS_LOG(LogCNBoard, Warning, TEXT("[ACNBoard] 셀 %s 이미 점유됨 - 기존 점유자 덮어씀"), *Coord.ToString());
	}

	Cell->Occupant = NewOccupant;
	return true;
}

void ACNBoard::ClearOccupant(const FCNGridCoord& Coord)
{
	FCNCellData* Cell = GetCellDataMutable(Coord);
	if (!Cell)
	{
		GLS_LOG(LogCNBoard, Error, TEXT("[ACNBoard] ClearOccupant 실패 - 유효하지 않은 좌표 %s"), *Coord.ToString());
		return;
	}
	Cell->Occupant = nullptr;
}

bool ACNBoard::IsOccupied(const FCNGridCoord& Coord) const
{
	const FCNCellData* Cell = GetCellData(Coord);
	return Cell && Cell->IsOccupied();
}

AActor* ACNBoard::GetOccupant(const FCNGridCoord& Coord) const
{
	const FCNCellData* Cell = GetCellData(Coord);
	return Cell ? Cell->Occupant.Get() : nullptr;
}

/*--------------------------------------------
	하이라이트
--------------------------------------------*/

void ACNBoard::SetCellHighlight(const FCNGridCoord& Coord, ECNHighlightType HighlightType)
{
	FCNCellData* Cell = GetCellDataMutable(Coord);
	if (!Cell)
	{
		GLS_LOG(LogCNBoard, Error, TEXT("[ACNBoard] SetCellHighlight 실패 - 유효하지 않은 좌표 %s"), *Coord.ToString());
		return;
	}

	Cell->HighlightType = HighlightType;
	ApplyHighlight(*Cell);
}

void ACNBoard::SetCellHighlightBatch(const TArray<FCNGridCoord>& Coords, ECNHighlightType HighlightType)
{
	for (const FCNGridCoord& Coord : Coords)
	{
		FCNCellData* Cell = GetCellDataMutable(Coord);
		if (Cell)
		{
			Cell->HighlightType = HighlightType;
			ApplyHighlight(*Cell);
		}
	}
}

void ACNBoard::ClearAllHighlights()
{
	for (FCNCellData& Cell : Cells)
	{
		if (Cell.HighlightType != ECNHighlightType::None)
		{
			Cell.HighlightType = ECNHighlightType::None;
			ApplyHighlight(Cell);
		}
	}
}

/*--------------------------------------------
	Internal Logic
--------------------------------------------*/

void ACNBoard::InitializeCells()
{
	// 기존 셀 메시 컴포넌트 정리
	for (FCNCellData& Cell : Cells)
	{
		if (Cell.MeshComp)
		{
			Cell.MeshComp->DestroyComponent();
		}
	}
	Cells.Empty();
	Cells.Reserve(BoardConfig.GetTotalCells());

	// 셀 생성: 셀당 개별 StaticMeshComponent + DynamicMaterialInstance
	for (int32 Row = 0; Row < BoardConfig.NumRows; ++Row)
	{
		for (int32 Col = 0; Col < BoardConfig.NumCols; ++Col)
		{
			FCNCellData CellData;
			CellData.Coord = FCNGridCoord(Row, Col);

			// StaticMeshComponent 생성
			const FName CompName = *FString::Printf(TEXT("Tile_%d_%d"), Row, Col);
			UStaticMeshComponent* MeshComp = NewObject<UStaticMeshComponent>(this, CompName);
			MeshComp->SetupAttachment(SceneRoot);
			MeshComp->RegisterComponent();

			if (TileMesh)
			{
				MeshComp->SetStaticMesh(TileMesh);
			}

			// 로컬 위치 + 스케일 설정
			const FVector LocalPos = CoordToLocalPosition(CellData.Coord);
			const float MeshScale = BoardConfig.CellSize / 100.0f;
			MeshComp->SetRelativeLocation(LocalPos);
			MeshComp->SetRelativeScale3D(FVector(MeshScale, MeshScale, MeshScale));

			// 충돌: Visibility 채널만 Block (레이트레이스용)
			MeshComp->SetCollisionEnabled(ECollisionEnabled::QueryOnly);
			MeshComp->SetCollisionResponseToAllChannels(ECR_Ignore);
			MeshComp->SetCollisionResponseToChannel(ECC_Visibility, ECR_Block);

			// DynamicMaterialInstance 생성
			if (TileMaterial)
			{
				UMaterialInstanceDynamic* DynMat = UMaterialInstanceDynamic::Create(TileMaterial, this);
				DynMat->SetVectorParameterValue(TEXT("Color"), GetHighlightColor(ECNHighlightType::None));
				MeshComp->SetMaterial(0, DynMat);
				CellData.DynMaterial = DynMat;
			}

			CellData.MeshComp = MeshComp;
			Cells.Add(CellData);
		}
	}
}

void ACNBoard::InitializeWalls()
{
	if (!WallISM)
	{
		return;
	}

	WallISM->ClearInstances();

	if (WallMesh)
	{
		WallISM->SetStaticMesh(WallMesh);
	}
	if (WallMaterial)
	{
		WallISM->SetMaterial(0, WallMaterial);
	}

	const FVector2D BoardExtent = BoardConfig.GetBoardExtent();
	const float Margin = BoardConfig.WallMargin;
	const float Thickness = BoardConfig.WallThickness;
	const float Height = BoardConfig.WallHeight;
	const float HalfThickness = Thickness * 0.5f;

	const float HorizontalLength = BoardExtent.X + 2.0f * (Margin + Thickness);
	const float VerticalLength = BoardExtent.Y + 2.0f * (Margin + Thickness);

	const float CenterX = BoardExtent.X * 0.5f;
	const float CenterY = BoardExtent.Y * 0.5f;

	// South (Y-)
	{
		const FVector Pos(CenterX, -Margin - HalfThickness, Height * 0.5f);
		const FVector Scale(HorizontalLength / 100.0f, Thickness / 100.0f, Height / 100.0f);
		WallISM->AddInstance(FTransform(FRotator::ZeroRotator, Pos, Scale), false);
	}
	// North (Y+)
	{
		const FVector Pos(CenterX, BoardExtent.Y + Margin + HalfThickness, Height * 0.5f);
		const FVector Scale(HorizontalLength / 100.0f, Thickness / 100.0f, Height / 100.0f);
		WallISM->AddInstance(FTransform(FRotator::ZeroRotator, Pos, Scale), false);
	}
	// West (X-)
	{
		const FVector Pos(-Margin - HalfThickness, CenterY, Height * 0.5f);
		const FVector Scale(Thickness / 100.0f, VerticalLength / 100.0f, Height / 100.0f);
		WallISM->AddInstance(FTransform(FRotator::ZeroRotator, Pos, Scale), false);
	}
	// East (X+)
	{
		const FVector Pos(BoardExtent.X + Margin + HalfThickness, CenterY, Height * 0.5f);
		const FVector Scale(Thickness / 100.0f, VerticalLength / 100.0f, Height / 100.0f);
		WallISM->AddInstance(FTransform(FRotator::ZeroRotator, Pos, Scale), false);
	}

	WallISM->MarkRenderStateDirty();
}

void ACNBoard::ApplyHighlight(FCNCellData& Cell)
{
	if (!Cell.DynMaterial)
	{
		return;
	}
	Cell.DynMaterial->SetVectorParameterValue(TEXT("Color"), GetHighlightColor(Cell.HighlightType));
}

FLinearColor ACNBoard::GetHighlightColor(ECNHighlightType Type) const
{
	switch (Type)
	{
	case ECNHighlightType::None:     return HighlightColor_None;
	case ECNHighlightType::Selected: return HighlightColor_Selected;
	case ECNHighlightType::Movable:  return HighlightColor_Movable;
	case ECNHighlightType::Danger:   return HighlightColor_Danger;
	default:                         return HighlightColor_None;
	}
}

FVector ACNBoard::CoordToLocalPosition(const FCNGridCoord& Coord) const
{
	const float CellSize = BoardConfig.CellSize;
	const float HalfCell = CellSize * 0.5f;
	const FVector2D& Offset = BoardConfig.CellOffset;

	return FVector(
		Coord.Col * (CellSize + Offset.X) + HalfCell,
		Coord.Row * (CellSize + Offset.Y) + HalfCell,
		0.0f
	);
}