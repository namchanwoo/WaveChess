// Copyright CN Project. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "WaveChess/GAS/CNSoulRewardTypes.h"
#include "UCNUW_Card.generated.h"

class UButton;
class UImage;
class UTextBlock;

/**
 * 통합 카드 위젯 — 보상 선택 / 카드 컨테이너 / 초기 보유 카드에 공용 사용
 * BP에서 비주얼 배치, C++에서 데이터 바인딩 + 클릭/드래그 로직 처리
 */
UCLASS(Abstract, Blueprintable)
class CN_API UCNUW_Card : public UUserWidget
{
	GENERATED_BODY()

public:
	/*--------------------------------------------
		Public API
	--------------------------------------------*/

	/** 카드 데이터 설정 (외부에서 호출) */
	UFUNCTION(BlueprintCallable, Category = "CN|UI")
	void InitFromReward(const FCNSoulReward& InReward);

	/** 카드 보상 데이터 반환 */
	UFUNCTION(BlueprintCallable, Category = "CN|UI")
	const FCNSoulReward& GetRewardData() const { return CachedReward; }

protected:
	/*--------------------------------------------
		Override Functions
	--------------------------------------------*/

	//~ Begin UUserWidget Interface
	virtual void NativeConstruct() override;
	//~ End UUserWidget Interface

	/*--------------------------------------------
		Event Handlers
	--------------------------------------------*/

	/** 카드 버튼 클릭 */
	UFUNCTION()
	void OnCardButtonClicked();

	/** BP에서 호버 비주얼 처리 (하이라이트/스케일 등) */
	UFUNCTION(BlueprintImplementableEvent, Category = "CN|UI")
	void BP_OnHoverStateChanged(bool bIsHovered);

private:
	/*--------------------------------------------
		Internal Logic
	--------------------------------------------*/

	/** 호버 시작 */
	UFUNCTION()
	void OnCardButtonHovered();

	/** 호버 종료 */
	UFUNCTION()
	void OnCardButtonUnhovered();

	/*--------------------------------------------
		BindWidget — BP에서 배치
	--------------------------------------------*/

	/** 카드 클릭/호버 영역 */
	UPROPERTY(meta = (BindWidget))
	TObjectPtr<UButton> CardButton;

	/** 보상 아이콘 */
	UPROPERTY(meta = (BindWidget))
	TObjectPtr<UImage> Icon_Card;

	/** 보상 이름 */
	UPROPERTY(meta = (BindWidget))
	TObjectPtr<UTextBlock> Text_Name;

	/** 보상 설명 */
	UPROPERTY(meta = (BindWidget))
	TObjectPtr<UTextBlock> Text_Description;

	/*--------------------------------------------
		Runtime State
	--------------------------------------------*/

	/** 캐싱된 보상 데이터 */
	FCNSoulReward CachedReward;

public:
	/*--------------------------------------------
		Delegates
	--------------------------------------------*/

	/** 카드 클릭 시 브로드캐스트 (부모 위젯이 구독) */
	DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FCNOnCardClicked, UCNUW_Card*, Card);

	UPROPERTY(BlueprintAssignable, Category = "CN|Events")
	FCNOnCardClicked OnCardClicked;
};
