// Copyright CN Project. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "Abilities/Tasks/AbilityTask.h"
#include "WaveChess/Board/CNBoardTypes.h"
#include "UCNAbilityTask_WaitBoardInput.generated.h"

class UCNWaveChessSubsystem;

DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FCNOnBoardCellEvent, const FCNGridCoord&, Coord);

/**
 * 보드 셀 입력 대기 AbilityTask
 * Subsystem의 브로드캐스트를 구독하여 Click/Hover/Unhover 이벤트를 GA에 전달
 * 하이라이트 등 시각 처리는 이 태스크가 하지 않음 — 소비자(GA)가 델리게이트에 바인딩하여 처리
 */
UCLASS()
class CN_API UCNAbilityTask_WaitBoardInput : public UAbilityTask
{
	GENERATED_UCLASS_BODY()

public:
	/*--------------------------------------------
		Public API - Factory
	--------------------------------------------*/

	/**
	 * 보드 입력 대기 태스크 생성
	 * @param InValidCoords 유효 좌표 필터 (비어있으면 모든 좌표 통과)
	 */
	UFUNCTION(BlueprintCallable, Category = "CN|Ability|Tasks",
		meta = (HidePin = "OwningAbility", DefaultToSelf = "OwningAbility", BlueprintInternalUseOnly = "TRUE"))
	static UCNAbilityTask_WaitBoardInput* WaitBoardInput(
		UGameplayAbility* OwningAbility,
		FName TaskInstanceName,
		const TArray<FCNGridCoord>& InValidCoords);

	/*--------------------------------------------
		Override Functions
	--------------------------------------------*/

	//~ Begin UAbilityTask Interface
	virtual void Activate() override;
	virtual void OnDestroy(bool bAbilityEnded) override;
	//~ End UAbilityTask Interface

private:
	/*--------------------------------------------
		Internal Logic
	--------------------------------------------*/

	/** Subsystem 클릭 브로드캐스트 수신 */
	void HandleBoardCellClicked(const FCNGridCoord& Coord);

	/** Subsystem 호버 브로드캐스트 수신 */
	void HandleBoardCellHovered(const FCNGridCoord& Coord);

	/** Subsystem 호버 이탈 브로드캐스트 수신 */
	void HandleBoardCellUnhovered(const FCNGridCoord& Coord);

	/** 좌표가 유효 목록에 포함되는지 확인 (빈 목록이면 항상 true) */
	bool IsCoordValid(const FCNGridCoord& Coord) const;

	/*--------------------------------------------
		Configuration
	--------------------------------------------*/

	/** 유효 좌표 필터 (비어있으면 모든 좌표 통과) */
	TArray<FCNGridCoord> ValidCoords;

	/*--------------------------------------------
		Cached References
	--------------------------------------------*/

	/** 브로드캐스트 핸들 */
	FDelegateHandle ClickHandle;
	FDelegateHandle HoverHandle;
	FDelegateHandle UnhoverHandle;

public:
	/*--------------------------------------------
		Delegates
	--------------------------------------------*/

	/** 유효 셀 클릭 시 */
	UPROPERTY(BlueprintAssignable)
	FCNOnBoardCellEvent OnCellClicked;

	/** 유효 셀 호버 진입 시 */
	UPROPERTY(BlueprintAssignable)
	FCNOnBoardCellEvent OnCellHovered;

	/** 유효 셀 호버 이탈 시 */
	UPROPERTY(BlueprintAssignable)
	FCNOnBoardCellEvent OnCellUnhovered;
};