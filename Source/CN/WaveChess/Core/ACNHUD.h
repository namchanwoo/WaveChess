// Copyright CN Project. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/HUD.h"
#include "ACNHUD.generated.h"

class UCNUW_CombatSystemHUD;
class ACNUnit;
struct FCNSoulReward;

/**
 * Wave Chess HUD
 * 루트 HUD 위젯(UCNUW_WaveChessHUD BP 서브클래스) 생성 및 바인딩
 */
UCLASS()
class CN_API ACNHUD : public AHUD
{
	GENERATED_BODY()

public:
	/*--------------------------------------------
		Override Functions
	--------------------------------------------*/

	//~ Begin AActor Interface
	virtual void BeginPlay() override;
	//~ End AActor Interface

	/*--------------------------------------------
		Public API
	--------------------------------------------*/

	/** HUD 위젯 반환 */
	FORCEINLINE UCNUW_CombatSystemHUD* GetHUDWidget() const { return HUDWidget; }

	/** 소울 보상 카드 선택 UI 표시 (BattleSubsystem에서 호출) */
	void ShowCardSelection(ACNUnit* Unit, const TArray<FCNSoulReward>& Rewards);

private:
	/*--------------------------------------------
		Internal Logic
	--------------------------------------------*/

	/** 카드 선택 완료 콜백 — 보상 적용 + 입력 복원 */
	UFUNCTION()
	void OnCardSelectionComplete(ACNUnit* Unit, const FCNSoulReward& SelectedReward);

protected:
	/*--------------------------------------------
		Configuration
	--------------------------------------------*/

	/** 루트 HUD 위젯 BP 클래스 (에디터에서 할당) */
	UPROPERTY(EditDefaultsOnly, Category = "CN|UI")
	TSubclassOf<UCNUW_CombatSystemHUD> HUDWidgetClass;

private:
	/*--------------------------------------------
		Runtime State
	--------------------------------------------*/

	/** 생성된 HUD 위젯 인스턴스 */
	UPROPERTY()
	TObjectPtr<UCNUW_CombatSystemHUD> HUDWidget;
};