// Copyright CN Project. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "WaveChess/Board/CNBoardTypes.h"
#include "ACNBoard.generated.h"

class UInstancedStaticMeshComponent;
class USceneComponent;
class UStaticMeshComponent;

/**
 * 6행 3열 웨이브 체스 보드
 * 타일: 셀당 개별 StaticMeshComponent + DynamicMaterialInstance
 * 벽: ISM (4 인스턴스, 커스터마이징 불필요)
 */
UCLASS()
class CN_API ACNBoard : public AActor
{
	GENERATED_BODY()

public:
	/** 기본 생성자 */
	ACNBoard();

protected:
	/*--------------------------------------------
		Override Functions
	--------------------------------------------*/

	//~ Begin AActor Interface
	/** 게임 시작 시 보드 생성 */
	virtual void BeginPlay() override;
	//~ End AActor Interface

public:
	/*--------------------------------------------
		Public API - 보드 생성
	--------------------------------------------*/

	/** 보드 전체 생성/재생성 */
	UFUNCTION(CallInEditor, BlueprintCallable, Category = "CN|Board")
	void BuildBoard();

	/*--------------------------------------------
		Public API - 좌표 변환
	--------------------------------------------*/

	/** 그리드 좌표 → 월드 위치 (셀 중심) */
	UFUNCTION(BlueprintCallable, Category = "CN|Board")
	FVector GridToWorld(const FCNGridCoord& Coord) const;

	/** 월드 위치 → 그리드 좌표 (보드 범위 밖이면 (-1,-1) 반환) */
	UFUNCTION(BlueprintCallable, Category = "CN|Board")
	FCNGridCoord WorldToGrid(const FVector& WorldPos) const;

	/** 좌표 → 선형 인덱스 */
	UFUNCTION(BlueprintCallable, Category = "CN|Board")
	int32 CoordToIndex(const FCNGridCoord& Coord) const;

	/** 선형 인덱스 → 좌표 */
	UFUNCTION(BlueprintCallable, Category = "CN|Board")
	FCNGridCoord IndexToCoord(int32 Index) const;

	/** 좌표 유효성 검사 */
	UFUNCTION(BlueprintCallable, Category = "CN|Board")
	bool IsValidCoord(const FCNGridCoord& Coord) const;

	/*--------------------------------------------
		Public API - 셀 접근
	--------------------------------------------*/

	/** 셀 데이터 읽기 (범위 밖이면 nullptr) */
	const FCNCellData* GetCellData(const FCNGridCoord& Coord) const;

	/** 셀 데이터 쓰기 (범위 밖이면 nullptr) */
	FCNCellData* GetCellDataMutable(const FCNGridCoord& Coord);

	/** 인접 셀 좌표 반환 (4방향, 유효한 좌표만) */
	UFUNCTION(BlueprintCallable, Category = "CN|Board")
	TArray<FCNGridCoord> GetAdjacentCoords(const FCNGridCoord& Coord) const;

	/*--------------------------------------------
		Public API - 점유
	--------------------------------------------*/

	/** 셀에 유닛 배치 */
	UFUNCTION(BlueprintCallable, Category = "CN|Board")
	bool SetOccupant(const FCNGridCoord& Coord, AActor* NewOccupant);

	/** 셀 점유 해제 */
	UFUNCTION(BlueprintCallable, Category = "CN|Board")
	void ClearOccupant(const FCNGridCoord& Coord);

	/** 셀 점유 여부 */
	UFUNCTION(BlueprintCallable, Category = "CN|Board")
	bool IsOccupied(const FCNGridCoord& Coord) const;

	/** 점유 유닛 반환 */
	UFUNCTION(BlueprintCallable, Category = "CN|Board")
	AActor* GetOccupant(const FCNGridCoord& Coord) const;

	/*--------------------------------------------
		Public API - 하이라이트
	--------------------------------------------*/

	/** 단일 셀 하이라이트 설정 */
	UFUNCTION(BlueprintCallable, Category = "CN|Board")
	void SetCellHighlight(const FCNGridCoord& Coord, ECNHighlightType HighlightType);

	/** 복수 셀 일괄 하이라이트 */
	UFUNCTION(BlueprintCallable, Category = "CN|Board")
	void SetCellHighlightBatch(const TArray<FCNGridCoord>& Coords, ECNHighlightType HighlightType);

	/** 전체 하이라이트 초기화 */
	UFUNCTION(BlueprintCallable, Category = "CN|Board")
	void ClearAllHighlights();

	/*--------------------------------------------
		Public API - Getter
	--------------------------------------------*/

	/** 보드 설정 반환 */
	FORCEINLINE const FCNBoardConfig& GetBoardConfig() const { return BoardConfig; }

	/** 벽 ISM 반환 */
	FORCEINLINE UInstancedStaticMeshComponent* GetWallISM() const { return WallISM; }

private:
	/*--------------------------------------------
		Internal Logic
	--------------------------------------------*/

	/** 셀 배열 초기화 + 셀별 StaticMeshComponent 생성 */
	void InitializeCells();

	/** 외곽 벽 ISM 인스턴스 생성 (4면) */
	void InitializeWalls();

	/** 하이라이트 타입 → 머티리얼 색상으로 변환하여 적용 */
	void ApplyHighlight(FCNCellData& Cell);

	/** 하이라이트 타입에 대응하는 색상 반환 */
	FLinearColor GetHighlightColor(ECNHighlightType Type) const;

	/** 셀 좌표 → 로컬 위치 (셀 중심) */
	FVector CoordToLocalPosition(const FCNGridCoord& Coord) const;

protected:
	/*--------------------------------------------
		Configuration
	--------------------------------------------*/

	/** 보드 설정 */
	UPROPERTY(EditAnywhere, Category = "CN|Config")
	FCNBoardConfig BoardConfig;

	/** 타일 메시 */
	UPROPERTY(EditAnywhere, Category = "CN|Visual")
	TObjectPtr<UStaticMesh> TileMesh;

	/** 타일 베이스 머티리얼 (Vector Parameter "Color" 필요) */
	UPROPERTY(EditAnywhere, Category = "CN|Visual")
	TObjectPtr<UMaterialInterface> TileMaterial;

	/** 벽 메시 */
	UPROPERTY(EditAnywhere, Category = "CN|Visual")
	TObjectPtr<UStaticMesh> WallMesh;

	/** 벽 머티리얼 */
	UPROPERTY(EditAnywhere, Category = "CN|Visual")
	TObjectPtr<UMaterialInterface> WallMaterial;

	/** 하이라이트 색상 — None (기본 타일 색) */
	UPROPERTY(EditAnywhere, Category = "CN|Visual|Highlight")
	FLinearColor HighlightColor_None = FLinearColor(0.15f, 0.15f, 0.15f, 1.0f);

	/** 하이라이트 색상 — Selected */
	UPROPERTY(EditAnywhere, Category = "CN|Visual|Highlight")
	FLinearColor HighlightColor_Selected = FLinearColor(0.2f, 0.5f, 1.0f, 1.0f);

	/** 하이라이트 색상 — Movable */
	UPROPERTY(EditAnywhere, Category = "CN|Visual|Highlight")
	FLinearColor HighlightColor_Movable = FLinearColor(0.2f, 0.9f, 0.3f, 1.0f);

	/** 하이라이트 색상 — Danger */
	UPROPERTY(EditAnywhere, Category = "CN|Visual|Highlight")
	FLinearColor HighlightColor_Danger = FLinearColor(1.0f, 0.2f, 0.2f, 1.0f);

private:
	/*--------------------------------------------
		Cached References
	--------------------------------------------*/

	/** 루트 씬 컴포넌트 */
	UPROPERTY(VisibleAnywhere, Category = "CN|Debug")
	TObjectPtr<USceneComponent> SceneRoot;

	/** 벽 ISM (4 인스턴스) */
	UPROPERTY(VisibleAnywhere, Category = "CN|Debug")
	TObjectPtr<UInstancedStaticMeshComponent> WallISM;

	/*--------------------------------------------
		Runtime State
	--------------------------------------------*/

	/** 셀 데이터 배열 (인덱스 = Row * NumCols + Col) */
	UPROPERTY()
	TArray<FCNCellData> Cells;
};