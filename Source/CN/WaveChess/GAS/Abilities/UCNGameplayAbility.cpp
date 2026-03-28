// Copyright CN Project. All Rights Reserved.

#include "WaveChess/GAS/Abilities/UCNGameplayAbility.h"

#include "AbilitySystemComponent.h"
#include "WaveChess/Unit/ACNUnit.h"
#include "WaveChess/GAS/UCNUnitAttributeSet.h"
#include "WaveChess/Board/ACNBoard.h"
#include "WaveChess/Core/CNGameplayTags.h"
#include "GLSMacroses.h"

DEFINE_LOG_CATEGORY_STATIC(LogCNAbility, Log, All);

/*--------------------------------------------
	Helpers - Actor Access
--------------------------------------------*/

ACNUnit* UCNGameplayAbility::GetOwnerUnit() const
{
	return Cast<ACNUnit>(GetAvatarActorFromActorInfo());
}

ACNBoard* UCNGameplayAbility::GetBoard() const
{
	ACNUnit* Unit = GetOwnerUnit();
	return Unit ? Unit->GetBoard() : nullptr;
}

const UCNUnitAttributeSet* UCNGameplayAbility::GetOwnerAttributeSet() const
{
	ACNUnit* Unit = GetOwnerUnit();
	return Unit ? Unit->GetAttributeSet() : nullptr;
}

/*--------------------------------------------
	Helpers - Combat
--------------------------------------------*/

float UCNGameplayAbility::CalculateDamage(float AttackerATK, float DefenderDEF)
{
	return FMath::Max(1.0f, AttackerATK - DefenderDEF);
}

void UCNGameplayAbility::ApplyDamageToTarget(ACNUnit* Target, float DamageAmount)
{
	if (!Target || DamageAmount <= 0.0f)
	{
		return;
	}

	if (!DamageGEClass)
	{
		GLS_LOG(LogCNAbility, Error, TEXT("[UCNGA_Base] DamageGEClass nullptr — BP에서 GE_Damage 할당 필요"));
		return;
	}

	UAbilitySystemComponent* TargetASC = Target->GetAbilitySystemComponent();
	UAbilitySystemComponent* SourceASC = GetAbilitySystemComponentFromActorInfo();
	if (!TargetASC || !SourceASC)
	{
		return;
	}

	FGameplayEffectSpecHandle SpecHandle = MakeOutgoingGameplayEffectSpec(DamageGEClass, GetAbilityLevel());
	if (SpecHandle.IsValid())
	{
		SpecHandle.Data->SetSetByCallerMagnitude(TAG_CN_Data_Damage, DamageAmount);
		SourceASC->ApplyGameplayEffectSpecToTarget(*SpecHandle.Data.Get(), TargetASC);
	}
}

void UCNGameplayAbility::ApplyHealToTarget(ACNUnit* Target, float HealAmount)
{
	if (!Target || HealAmount <= 0.0f)
	{
		return;
	}

	if (!HealGEClass)
	{
		GLS_LOG(LogCNAbility, Error, TEXT("[UCNGA_Base] HealGEClass nullptr — BP에서 GE_Heal 할당 필요"));
		return;
	}

	UAbilitySystemComponent* TargetASC = Target->GetAbilitySystemComponent();
	UAbilitySystemComponent* SourceASC = GetAbilitySystemComponentFromActorInfo();
	if (!TargetASC || !SourceASC)
	{
		return;
	}

	FGameplayEffectSpecHandle SpecHandle = MakeOutgoingGameplayEffectSpec(HealGEClass, GetAbilityLevel());
	if (SpecHandle.IsValid())
	{
		SpecHandle.Data->SetSetByCallerMagnitude(TAG_CN_Data_Heal, HealAmount);
		SourceASC->ApplyGameplayEffectSpecToTarget(*SpecHandle.Data.Get(), TargetASC);
	}
}