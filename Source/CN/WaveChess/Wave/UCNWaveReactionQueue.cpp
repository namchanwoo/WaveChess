// Copyright CN Project. All Rights Reserved.

#include "WaveChess/Wave/UCNWaveReactionQueue.h"

#include "AbilitySystemComponent.h"
#include "AbilitySystemBlueprintLibrary.h"
#include "WaveChess/Unit/ACNUnit.h"
#include "WaveChess/Core/CNGameplayTags.h"
#include "WaveChess/Core/UCNWaveChessSubsystem.h"
#include "GLSMacroses.h"

DEFINE_LOG_CATEGORY_STATIC(LogCNWaveQueue, Log, All);

/*--------------------------------------------
	Public API
--------------------------------------------*/

void UCNWaveReactionQueue::SetCurrentTurnFaction(FGameplayTag InFactionTag)
{
	CurrentTurnFaction = InFactionTag;
}

void UCNWaveReactionQueue::EnqueueHit(const FCNWaveHitEntry& Entry)
{
	if (!Entry.HitUnit)
	{
		GLS_LOG(LogCNWaveQueue, Warning, TEXT("[UCNWaveReactionQueue] EnqueueHit — HitUnit nullptr, 무시"));
		return;
	}

	Queue.Add(Entry);
}

void UCNWaveReactionQueue::ProcessQueue()
{
	// HitOrder 기준 정렬
	Queue.Sort([](const FCNWaveHitEntry& A, const FCNWaveHitEntry& B)
	{
		return A.HitOrder < B.HitOrder;
	});

	GLS_LOG(LogCNWaveQueue, Display, TEXT("[UCNWaveReactionQueue] 큐 처리 시작 — %d개 엔트리"), Queue.Num());

	for (const FCNWaveHitEntry& Entry : Queue)
	{
		// GDD 16장: 사망 유닛 스킵
		if (ShouldSkipEntry(Entry))
		{
			GLS_LOG(LogCNWaveQueue, Display, TEXT("[UCNWaveReactionQueue] 스킵 — %s (사망)"),
				*Entry.HitUnit->GetName());
			continue;
		}

		// FGameplayEventData 구성
		FGameplayEventData Payload;
		Payload.EventTag = TAG_CN_Event_WaveHit;
		Payload.Target = Entry.HitUnit;
		Payload.EventMagnitude = static_cast<float>(Entry.HitOrder);

		// HandleGameplayEvent — 동기 실행, 히트 순서 보장
		UAbilitySystemComponent* TargetASC = Entry.HitUnit->GetAbilitySystemComponent();
		if (TargetASC)
		{
			GLS_LOG(LogCNWaveQueue, Display, TEXT("[UCNWaveReactionQueue] 이벤트 발송 — %s (Order: %d)"),
				*Entry.HitUnit->GetName(), Entry.HitOrder);

			TargetASC->HandleGameplayEvent(TAG_CN_Event_WaveHit, &Payload);
		}
	}

	// 큐 처리 완료 후 Dead 유닛 일괄 제거
	UWorld* World = GetWorld();
	if (World)
	{
		if (UCNWaveChessSubsystem* Subsystem = World->GetSubsystem<UCNWaveChessSubsystem>())
		{
			Subsystem->RemoveDeadUnits();
		}
	}

	Queue.Empty();

	GLS_LOG(LogCNWaveQueue, Display, TEXT("[UCNWaveReactionQueue] 큐 처리 완료"));
	OnQueueProcessingComplete.Broadcast();
}

void UCNWaveReactionQueue::ClearQueue()
{
	Queue.Empty();
	CurrentTurnFaction = FGameplayTag();
}

int32 UCNWaveReactionQueue::GetQueueSize() const
{
	return Queue.Num();
}

/*--------------------------------------------
	Internal Logic
--------------------------------------------*/

bool UCNWaveReactionQueue::ShouldSkipEntry(const FCNWaveHitEntry& Entry) const
{
	if (!Entry.HitUnit)
	{
		return true;
	}
	return Entry.HitUnit->IsDead();
}