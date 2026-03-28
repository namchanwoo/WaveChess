// Copyright CN Project. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "WaveChess/Turn/CNTurnTypes.h"
#include "UCNUW_TurnFlow.generated.h"

class UCNTurnManager;
class UTextBlock;

/**
 * 턴 플로우 표시 서브 위젯
 * 턴 번호, 진영, 페이즈, 입력 단계를 실시간 표시
 * BP에서 TextBlock 배치 후 BindWidget으로 연결
 */
UCLASS(Abstract, Blueprintable)
class CN_API UCNUW_TurnFlow : public UUserWidget
{
	GENERATED_BODY()

public:
	/*--------------------------------------------
		Public API
	--------------------------------------------*/

	/** TurnManager 바인딩 + 초기 상태 갱신 */
	UFUNCTION(BlueprintCallable, Category = "CN|UI")
	void BindToTurnManager(UCNTurnManager* InTurnManager);

protected:
	/*--------------------------------------------
		Override Functions
	--------------------------------------------*/

	//~ Begin UUserWidget Interface
	virtual void NativeDestruct() override;
	//~ End UUserWidget Interface

private:
	/*--------------------------------------------
		Internal Logic - Delegate Callbacks
	--------------------------------------------*/

	UFUNCTION()
	void OnPhaseChanged(ECNTurnPhase OldPhase, ECNTurnPhase NewPhase);

	UFUNCTION()
	void OnInputStepChanged(ECNInputStep NewStep);

	UFUNCTION()
	void OnTurnStarted(FGameplayTag Faction, int32 TurnNumber);

	UFUNCTION()
	void OnMatchEnded(ECNMatchResult Result);

	UFUNCTION()
	void OnUnitSelected(ACNUnit* Unit);

	/** 전체 UI 갱신 */
	void RefreshAll();

	/*--------------------------------------------
		Cached References
	--------------------------------------------*/

	UPROPERTY()
	TObjectPtr<UCNTurnManager> CachedTurnManager;

	/*--------------------------------------------
		BindWidget — BP에서 배치
	--------------------------------------------*/

	/** 턴 번호 + 진영 */
	UPROPERTY(meta = (BindWidget))
	TObjectPtr<UTextBlock> Txt_TurnInfo;

	/** 현재 페이즈 */
	UPROPERTY(meta = (BindWidget))
	TObjectPtr<UTextBlock> Txt_Phase;

	/** 입력 단계 안내 */
	UPROPERTY(meta = (BindWidget))
	TObjectPtr<UTextBlock> Txt_InputStep;

	/** 선택된 유닛 이름 */
	UPROPERTY(meta = (BindWidget))
	TObjectPtr<UTextBlock> Txt_SelectedUnit;
};