// Copyright CN Project. All Rights Reserved.

#include "WaveChess/Animation/UCNAnimNotify_GameplayEvent.h"

#include "AbilitySystemComponent.h"
#include "AbilitySystemInterface.h"
#include "Components/SkeletalMeshComponent.h"
#include "GLSMacroses.h"

DEFINE_LOG_CATEGORY_STATIC(LogCNAnimNotify, Log, All);

/*--------------------------------------------
	Override Functions
--------------------------------------------*/

void UCNAnimNotify_GameplayEvent::Notify(USkeletalMeshComponent* MeshComp, UAnimSequenceBase* Animation, const FAnimNotifyEventReference& EventReference)
{
	Super::Notify(MeshComp, Animation, EventReference);

	if (!EventTag.IsValid())
	{
		GLS_LOG(LogCNAnimNotify, Warning, TEXT("[AnimNotify_GE] EventTag 미설정 — 이벤트 발사 생략"));
		return;
	}

	AActor* Owner = MeshComp ? MeshComp->GetOwner() : nullptr;
	if (!Owner)
	{
		return;
	}

	IAbilitySystemInterface* ASI = Cast<IAbilitySystemInterface>(Owner);
	if (!ASI)
	{
		return;
	}

	UAbilitySystemComponent* ASC = ASI->GetAbilitySystemComponent();
	if (!ASC)
	{
		return;
	}

	FGameplayEventData Payload;
	Payload.EventTag = EventTag;
	Payload.Instigator = Owner;
	Payload.Target = Owner;

	ASC->HandleGameplayEvent(EventTag, &Payload);
}

FString UCNAnimNotify_GameplayEvent::GetNotifyName_Implementation() const
{
	return EventTag.IsValid()
		? FString::Printf(TEXT("GE: %s"), *EventTag.ToString())
		: TEXT("GE: (None)");
}