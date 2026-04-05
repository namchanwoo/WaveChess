// Copyright CN Project. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "WaveChess/GAS/CNSoulRewardTypes.h"
#include "UCNUW_CombatSystemHUD.generated.h"

class ACNUnit;
class UCNUW_CardContainer;
class UCNUW_CardSelection;

/**
 * 전투 시스템 루트 HUD 위젯
 * 카드 컨테이너 + 카드 선택 오버레이를 자식으로 소유
 * CardSelection은 기본 숨김, 소울 보상 시 표시
 */
UCLASS(Abstract, Blueprintable)
class CN_API UCNUW_CombatSystemHUD : public UUserWidget
{
	GENERATED_BODY()

public:
	/*--------------------------------------------
		Public API
	--------------------------------------------*/

	/** 카드 컨테이너 접근 */
	FORCEINLINE UCNUW_CardContainer* GetCardContainer() const { return CardContainer; }

	/** 카드 선택 오버레이 표시 — 게임 일시정지 중 호출 */
	UFUNCTION(BlueprintCallable, Category = "CN|UI")
	void ShowCardSelection(ACNUnit* Unit, const TArray<FCNSoulReward>& Rewards);

	/** 카드 선택 오버레이 숨김 */
	UFUNCTION(BlueprintCallable, Category = "CN|UI")
	void HideCardSelection();

private:
	/*--------------------------------------------
		BindWidget — BP에서 배치
	--------------------------------------------*/

	/** 하단 카드 컨테이너 (소울 보상 + 초기 보유 카드) */
	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UCNUW_CardContainer> CardContainer;

	/** 카드 선택 오버레이 (기본 숨김, 보상 시 표시) */
	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UCNUW_CardSelection> CardSelection;

	/** CardSelection 선택 완료 수신 → OnCardSelectionComplete 재브로드캐스트 */
	UFUNCTION()
	void OnCardSelected(ACNUnit* Unit, const FCNSoulReward& SelectedReward);

public:
	/*--------------------------------------------
		Delegates
	--------------------------------------------*/

	/** 카드 선택 완료 시 중계 (ACNHUD가 구독) */
	DECLARE_DYNAMIC_MULTICAST_DELEGATE_TwoParams(FCNOnCardSelectionComplete, ACNUnit*, Unit, const FCNSoulReward&, SelectedReward);

	UPROPERTY(BlueprintAssignable, Category = "CN|Events")
	FCNOnCardSelectionComplete OnCardSelectionComplete;
};