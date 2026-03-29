// Copyright CN Project. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "UCNUW_WaveChessHUD.generated.h"

class ACNPongActor;
class UCNUW_TurnFlow;
class UCNTurnManager;
class UTextBlock;

/**
 * Wave Chess 루트 HUD 위젯
 * 모든 게임 서브 위젯의 컨테이너 — ACNHUD에서 생성
 * BP에서 서브 위젯을 배치 후 BindWidget으로 연결
 */
UCLASS(Abstract, Blueprintable)
class CN_API UCNUW_WaveChessHUD : public UUserWidget
{
	GENERATED_BODY()

public:
	/*--------------------------------------------
		Public API
	--------------------------------------------*/

	/** TurnManager 바인딩 → 서브 위젯에 전파 */
	UFUNCTION(BlueprintCallable, Category = "CN|UI")
	void BindToTurnManager(UCNTurnManager* InTurnManager);

	/** PongActor 바인딩 (속도 표시용) */
	UFUNCTION(BlueprintCallable, Category = "CN|UI")
	void BindToPongActor(ACNPongActor* InPongActor);

protected:
	/*--------------------------------------------
		Override Functions
	--------------------------------------------*/

	//~ Begin UUserWidget Interface
	virtual void NativeTick(const FGeometry& MyGeometry, float InDeltaTime) override;
	//~ End UUserWidget Interface

private:
	/*--------------------------------------------
		BindWidget — BP에서 배치
	--------------------------------------------*/

	/** 턴 플로우 서브 위젯 */
	UPROPERTY(meta = (BindWidget))
	TObjectPtr<UCNUW_TurnFlow> WBP_TurnFlow;

	/** 퐁 구체 속도 텍스트 (선택 — BP에서 배치 시 자동 연결) */
	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UTextBlock> Text_PongSpeed;

	/*--------------------------------------------
		Cached References
	--------------------------------------------*/

	/** 퐁 액터 참조 */
	UPROPERTY()
	TObjectPtr<ACNPongActor> CachedPongActor;
};