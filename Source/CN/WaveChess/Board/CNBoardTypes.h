// Copyright CN Project. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "CNBoardTypes.generated.h"

/*--------------------------------------------
	Enums
--------------------------------------------*/

/** 셀 지형 타입 */
UENUM(BlueprintType)
enum class ECNTerrainType : uint8
{
	Normal		UMETA(DisplayName = "Normal"),
};

/** 셀 하이라이트 타입 */
UENUM(BlueprintType)
enum class ECNHighlightType : uint8
{
	None		UMETA(DisplayName = "None"),
	Selected	UMETA(DisplayName = "Selected"),
	Movable		UMETA(DisplayName = "Movable"),
	Danger		UMETA(DisplayName = "Danger"),
};

/*--------------------------------------------
	Structs
--------------------------------------------*/

/** 그리드 좌표 */
USTRUCT(BlueprintType)
struct FCNGridCoord
{
	GENERATED_BODY()

	/** 행 (0~5) */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "CN|Board")
	int32 Row = 0;

	/** 열 (0~2) */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "CN|Board")
	int32 Col = 0;

	FCNGridCoord() = default;
	FCNGridCoord(int32 InRow, int32 InCol) : Row(InRow), Col(InCol) {}

	/** 선형 인덱스 변환 */
	FORCEINLINE int32 ToIndex(int32 NumCols) const { return Row * NumCols + Col; }

	/** 선형 인덱스로부터 좌표 생성 */
	static FCNGridCoord FromIndex(int32 Index, int32 NumCols)
	{
		return FCNGridCoord(Index / NumCols, Index % NumCols);
	}

	FORCEINLINE bool operator==(const FCNGridCoord& Other) const
	{
		return Row == Other.Row && Col == Other.Col;
	}

	FORCEINLINE bool operator!=(const FCNGridCoord& Other) const
	{
		return !(*this == Other);
	}

	FORCEINLINE FString ToString() const
	{
		return FString::Printf(TEXT("(%d, %d)"), Row, Col);
	}
};

/** GetTypeHash 지원 (TMap 키 사용 가능) */
FORCEINLINE uint32 GetTypeHash(const FCNGridCoord& Coord)
{
	return HashCombine(GetTypeHash(Coord.Row), GetTypeHash(Coord.Col));
}

/** 개별 셀 데이터 */
USTRUCT(BlueprintType)
struct FCNCellData
{
	GENERATED_BODY()

	/** 그리드 좌표 */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "CN|Board")
	FCNGridCoord Coord;

	/** 지형 타입 */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "CN|Board")
	ECNTerrainType TerrainType = ECNTerrainType::Normal;

	/** 통행 가능 여부 */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "CN|Board")
	bool bPassable = true;

	/** 점유 중인 유닛 */
	UPROPERTY(BlueprintReadOnly, Category = "CN|Board")
	TObjectPtr<AActor> Occupant = nullptr;

	/** 현재 하이라이트 상태 */
	UPROPERTY(BlueprintReadOnly, Category = "CN|Board")
	ECNHighlightType HighlightType = ECNHighlightType::None;

	/** 타일 메시 컴포넌트 (ACNBoard에서 생성) */
	UPROPERTY()
	TObjectPtr<UStaticMeshComponent> MeshComp = nullptr;

	/** 다이나믹 머티리얼 인스턴스 (하이라이트 색상 제어) */
	UPROPERTY()
	TObjectPtr<UMaterialInstanceDynamic> DynMaterial = nullptr;

	/** 점유 여부 */
	FORCEINLINE bool IsOccupied() const { return Occupant != nullptr; }

	/** 이동 가능 여부 (통행 가능 + 미점유) */
	FORCEINLINE bool IsMovable() const { return bPassable && !IsOccupied(); }
};

/** 보드 설정 */
USTRUCT(BlueprintType)
struct FCNBoardConfig
{
	GENERATED_BODY()

	/** 행 수 */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "CN|Config", meta = (ClampMin = "1"))
	int32 NumRows = 6;

	/** 열 수 */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "CN|Config", meta = (ClampMin = "1"))
	int32 NumCols = 3;

	/** 셀 크기 (cm) */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "CN|Config", meta = (ClampMin = "10.0"))
	float CellSize = 100.0f;

	/** 셀 간 간격 오프셋 (X=열 방향, Y=행 방향) (cm) */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "CN|Config")
	FVector2D CellOffset = FVector2D::ZeroVector;

	/** 보드-벽 사이 간격 (cm) */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "CN|Config", meta = (ClampMin = "0.0"))
	float WallMargin = 20.0f;

	/** 벽 두께 (cm) */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "CN|Config", meta = (ClampMin = "1.0"))
	float WallThickness = 10.0f;

	/** 벽 높이 (cm) */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "CN|Config", meta = (ClampMin = "1.0"))
	float WallHeight = 50.0f;

	/** 전체 셀 수 */
	FORCEINLINE int32 GetTotalCells() const { return NumRows * NumCols; }

	/** 보드 크기 (Width, Height) in cm — 셀 간 오프셋 포함 */
	FORCEINLINE FVector2D GetBoardExtent() const
	{
		return FVector2D(
			NumCols * CellSize + (NumCols - 1) * CellOffset.X,
			NumRows * CellSize + (NumRows - 1) * CellOffset.Y
		);
	}
};