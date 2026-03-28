// Copyright CN Project. All Rights Reserved.

#include "WaveChess/GAS/UCNAbilitySet.h"

#include "AbilitySystemComponent.h"
#include "Abilities/GameplayAbility.h"
#include "GLSMacroses.h"

DEFINE_LOG_CATEGORY_STATIC(LogCNAbilitySet, Log, All);

void UCNAbilitySet::GiveToAbilitySystem(UAbilitySystemComponent* ASC, FCNAbilitySet_GrantedHandles& OutHandles) const
{
	if (!ASC)
	{
		GLS_LOG(LogCNAbilitySet, Error, TEXT("[UCNAbilitySet] GiveToAbilitySystem 실패 — ASC nullptr"));
		return;
	}

	// 1. AttributeSet 동적 생성 + ASC에 등록
	for (const FCNAbilitySet_AttributeSet& Entry : GrantedAttributes)
	{
		if (!Entry.AttributeSet)
		{
			GLS_LOG(LogCNAbilitySet, Warning, TEXT("[UCNAbilitySet] AttributeSet 클래스 nullptr — 생략"));
			continue;
		}

		UAttributeSet* NewSet = NewObject<UAttributeSet>(ASC->GetOwner(), Entry.AttributeSet);
		ASC->AddSpawnedAttribute(NewSet);
		OutHandles.AttributeSets.Add(NewSet);
	}

	// 2. GameplayEffect 부여 (스탯 초기화 GE 포함)
	for (const FCNAbilitySet_Effect& Entry : GrantedEffects)
	{
		if (!Entry.Effect)
		{
			GLS_LOG(LogCNAbilitySet, Warning, TEXT("[UCNAbilitySet] Effect 클래스 nullptr — 생략"));
			continue;
		}

		FGameplayEffectContextHandle ContextHandle = ASC->MakeEffectContext();
		ContextHandle.AddSourceObject(this);

		FGameplayEffectSpecHandle SpecHandle = ASC->MakeOutgoingSpec(Entry.Effect, Entry.EffectLevel, ContextHandle);
		if (SpecHandle.IsValid())
		{
			FActiveGameplayEffectHandle EffectHandle = ASC->ApplyGameplayEffectSpecToSelf(*SpecHandle.Data.Get());
			OutHandles.EffectHandles.Add(EffectHandle);
		}
	}

	// 3. GameplayAbility 부여
	for (const FCNAbilitySet_Ability& Entry : GrantedAbilities)
	{
		if (!Entry.Ability)
		{
			GLS_LOG(LogCNAbilitySet, Warning, TEXT("[UCNAbilitySet] Ability 클래스 nullptr — 생략"));
			continue;
		}

		FGameplayAbilitySpec AbilitySpec(Entry.Ability, Entry.AbilityLevel, INDEX_NONE, const_cast<UCNAbilitySet*>(this));
		FGameplayAbilitySpecHandle Handle = ASC->GiveAbility(AbilitySpec);
		OutHandles.AbilityHandles.Add(Handle);
	}
}

void FCNAbilitySet_GrantedHandles::RemoveFromAbilitySystem(UAbilitySystemComponent* ASC)
{
	if (!ASC)
	{
		return;
	}

	for (const FGameplayAbilitySpecHandle& Handle : AbilityHandles)
	{
		if (Handle.IsValid())
		{
			ASC->ClearAbility(Handle);
		}
	}

	for (const FActiveGameplayEffectHandle& Handle : EffectHandles)
	{
		if (Handle.IsValid())
		{
			ASC->RemoveActiveGameplayEffect(Handle);
		}
	}

	// AttributeSet은 Owner의 서브오브젝트이므로 명시적 제거는 하지 않음
	// (Owner Destroy 시 자동 정리)

	AbilityHandles.Reset();
	EffectHandles.Reset();
	AttributeSets.Reset();
}