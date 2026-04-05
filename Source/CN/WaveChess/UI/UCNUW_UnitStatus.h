// Copyright CN Project. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "GameplayEffectTypes.h"
#include "UCNUW_UnitStatus.generated.h"

class ACNUnit;
class UProgressBar;
class UTextBlock;

/**
 * 유닛 머리 위 상태 위젯
 * HP 바 + ActionGauge 표시
 * ACNUnit의 WidgetComponent에 의해 생성, InitFromUnit으로 바인딩
 */
UCLASS(Abstract, Blueprintable)
class CN_API UCNUW_UnitStatus : public UUserWidget
{
	GENERATED_BODY()

public:
	/*--------------------------------------------
		Public API
	--------------------------------------------*/

	/** 유닛 바인딩 — ASC 어트리뷰트 변화 구독 + 초기값 설정 */
	UFUNCTION(BlueprintCallable, Category = "CN|UI")
	void InitFromUnit(ACNUnit* InUnit);

protected:
	/*--------------------------------------------
		Override Functions
	--------------------------------------------*/

	//~ Begin UUserWidget Interface
	/** 위젯 파괴 시 ASC 델리게이트 해제 */
	virtual void NativeDestruct() override;
	//~ End UUserWidget Interface

private:
	/*--------------------------------------------
		Internal Logic - ASC Callbacks
	--------------------------------------------*/

	/** HP 어트리뷰트 변화 수신 */
	void OnHPChanged(const FOnAttributeChangeData& ChangeData);

	/** MaxHP 어트리뷰트 변화 수신 */
	void OnMaxHPChanged(const FOnAttributeChangeData& ChangeData);

	/** ActionGauge 어트리뷰트 변화 수신 */
	void OnActionGaugeChanged(const FOnAttributeChangeData& ChangeData);

	/** MaxActionGauge 어트리뷰트 변화 수신 */
	void OnMaxActionGaugeChanged(const FOnAttributeChangeData& ChangeData);

	/** 소울 카운트 변화 수신 (ACNUnit 델리게이트) */
	UFUNCTION()
	void OnSoulCountChanged(ACNUnit* Unit, int32 NewCount);

	/*--------------------------------------------
		Internal Logic
	--------------------------------------------*/

	/** HP 바 퍼센트 갱신 */
	void UpdateHPBar();

	/** ActionGauge 바 퍼센트 갱신 */
	void UpdateActionGaugeBar();

	/** 소울 바 퍼센트 갱신 */
	void UpdateSoulBar();

private:
	/*--------------------------------------------
		BindWidget — BP에서 배치
	--------------------------------------------*/

	/** HP 진행 바 */
	UPROPERTY(meta = (BindWidget))
	TObjectPtr<UProgressBar> HPBar;

	/** 현재체력/최대체력 텍스트 (예: "45 / 100") */
	UPROPERTY(meta = (BindWidget))
	TObjectPtr<UTextBlock> Text_HP;

	/** ActionGauge 진행 바 */
	UPROPERTY(meta = (BindWidget))
	TObjectPtr<UProgressBar> ActionGaugeBar;

	/** 소울 수집 진행 바 (아군만 표시) */
	UPROPERTY(meta = (BindWidget))
	TObjectPtr<UProgressBar> SoulBar;

	/*--------------------------------------------
		Cached References
	--------------------------------------------*/

	/** 바인딩된 유닛 (약참조) */
	TWeakObjectPtr<ACNUnit> OwnerUnit;

	/*--------------------------------------------
		Runtime State
	--------------------------------------------*/

	/** 캐싱된 HP (ASC 콜백으로 갱신) */
	float CachedHP = 0.0f;

	/** 캐싱된 MaxHP (ASC 콜백으로 갱신) */
	float CachedMaxHP = 1.0f;

	/** 캐싱된 ActionGauge */
	float CachedActionGauge = 0.0f;

	/** 캐싱된 MaxActionGauge */
	float CachedMaxActionGauge = 100.0f;

	/** 캐싱된 소울 카운트 */
	int32 CachedSoulCount = 0;
};