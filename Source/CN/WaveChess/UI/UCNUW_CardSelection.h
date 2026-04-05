// Copyright CN Project. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "WaveChess/GAS/CNSoulRewardTypes.h"
#include "UCNUW_CardSelection.generated.h"

class ACNUnit;
class UCNUW_Card;
class UPanelWidget;

/**
 * 소울 보상 카드 선택 오버레이 — 3장 카드 표시, 1장 선택
 * 게임 일시정지 중 화면 중앙에 표시, 선택 후 자동 제거
 */
UCLASS(Abstract, Blueprintable)
class CN_API UCNUW_CardSelection : public UUserWidget
{
	GENERATED_BODY()

public:
	/*--------------------------------------------
		Public API
	--------------------------------------------*/

	/** 보상 카드 3장 표시 (외부에서 호출) */
	UFUNCTION(BlueprintCallable, Category = "CN|UI")
	void ShowRewards(ACNUnit* InUnit, const TArray<FCNSoulReward>& Rewards);

protected:
	/*--------------------------------------------
		Override Functions
	--------------------------------------------*/

	//~ Begin UUserWidget Interface
	virtual void NativeDestruct() override;
	//~ End UUserWidget Interface

private:
	/*--------------------------------------------
		Internal Logic
	--------------------------------------------*/

	/** 카드 클릭 처리 — 선택 완료 브로드캐스트 + 자기 제거 */
	UFUNCTION()
	void OnCardSelected(UCNUW_Card* SelectedCard);

	/*--------------------------------------------
		BindWidget — BP에서 배치
	--------------------------------------------*/

	/** 카드 컨테이너 (HorizontalBox — BP에서 배치) */
	UPROPERTY(meta = (BindWidget))
	TObjectPtr<UPanelWidget> CardContainer;

protected:
	/*--------------------------------------------
		Configuration
	--------------------------------------------*/

	/** 카드 위젯 BP 클래스 */
	UPROPERTY(EditDefaultsOnly, Category = "CN|Config")
	TSubclassOf<UCNUW_Card> CardWidgetClass;

private:
	/*--------------------------------------------
		Runtime State
	--------------------------------------------*/

	/** 생성된 카드 위젯 인스턴스 */
	UPROPERTY()
	TArray<TObjectPtr<UCNUW_Card>> CardWidgets;

	/** 보상 대상 유닛 */
	TWeakObjectPtr<ACNUnit> TargetUnit;

public:
	/*--------------------------------------------
		Delegates
	--------------------------------------------*/

	/** 선택 완료 시 브로드캐스트 (ACNHUD가 구독) */
	DECLARE_DYNAMIC_MULTICAST_DELEGATE_TwoParams(FCNOnRewardSelectionComplete, ACNUnit*, Unit, const FCNSoulReward&, SelectedReward);

	UPROPERTY(BlueprintAssignable, Category = "CN|Events")
	FCNOnRewardSelectionComplete OnRewardSelectionComplete;
};
