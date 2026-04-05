// Copyright CN Project. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "Animation/AnimNotifies/AnimNotify.h"
#include "GameplayTagContainer.h"
#include "UCNAnimNotify_GameplayEvent.generated.h"

/**
 * 몽타주 타이밍에 GameplayEvent를 ASC로 발사하는 AnimNotify
 * 어빌리티에서 WaitGameplayEvent로 수신하여 타격 판정 등에 활용
 */
UCLASS(DisplayName = "CN: Send Gameplay Event")
class CN_API UCNAnimNotify_GameplayEvent : public UAnimNotify
{
	GENERATED_BODY()

protected:
	/*--------------------------------------------
		Override Functions
	--------------------------------------------*/

	//~ Begin UAnimNotify Interface
	/** 노티파이 발동 — 소유 액터 ASC에 GameplayEvent 전송 */
	virtual void Notify(USkeletalMeshComponent* MeshComp, UAnimSequenceBase* Animation, const FAnimNotifyEventReference& EventReference) override;

	/** 에디터 표시 이름 */
	virtual FString GetNotifyName_Implementation() const override;
	//~ End UAnimNotify Interface

protected:
	/*--------------------------------------------
		Configuration
	--------------------------------------------*/

	/** 발사할 GameplayEvent 태그 (예: CN.Event.AttackHit) */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "CN|Config", meta = (Categories = "CN.Event"))
	FGameplayTag EventTag;
};