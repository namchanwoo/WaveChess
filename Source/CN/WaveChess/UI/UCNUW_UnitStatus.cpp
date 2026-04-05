// Copyright CN Project. All Rights Reserved.

#include "WaveChess/UI/UCNUW_UnitStatus.h"

#include "AbilitySystemComponent.h"
#include "Components/ProgressBar.h"
#include "Components/TextBlock.h"
#include "WaveChess/Unit/ACNUnit.h"
#include "WaveChess/GAS/UCNUnitAttributeSet.h"
#include "GLSMacroses.h"

DEFINE_LOG_CATEGORY_STATIC(LogCNUnitStatus, Log, All);

/*--------------------------------------------
	Public API
--------------------------------------------*/

void UCNUW_UnitStatus::InitFromUnit(ACNUnit* InUnit)
{
	if (!InUnit)
	{
		GLS_LOG(LogCNUnitStatus, Error, TEXT("[UnitStatus] InitFromUnit 실패 — Unit nullptr"));
		return;
	}

	OwnerUnit = InUnit;

	UAbilitySystemComponent* ASC = InUnit->GetAbilitySystemComponent();
	if (!ASC)
	{
		GLS_LOG(LogCNUnitStatus, Error, TEXT("[UnitStatus] InitFromUnit 실패 — ASC nullptr"));
		return;
	}

	// HP / MaxHP 어트리뷰트 변화 구독
	ASC->GetGameplayAttributeValueChangeDelegate(UCNUnitAttributeSet::GetHPAttribute())
	    .AddUObject(this, &UCNUW_UnitStatus::OnHPChanged);

	ASC->GetGameplayAttributeValueChangeDelegate(UCNUnitAttributeSet::GetMaxHPAttribute())
	    .AddUObject(this, &UCNUW_UnitStatus::OnMaxHPChanged);

	// ActionGauge / MaxActionGauge 어트리뷰트 변화 구독
	ASC->GetGameplayAttributeValueChangeDelegate(UCNUnitAttributeSet::GetActionGaugeAttribute())
	    .AddUObject(this, &UCNUW_UnitStatus::OnActionGaugeChanged);

	ASC->GetGameplayAttributeValueChangeDelegate(UCNUnitAttributeSet::GetMaxActionGaugeAttribute())
	    .AddUObject(this, &UCNUW_UnitStatus::OnMaxActionGaugeChanged);

	// 초기값 세팅
	const UCNUnitAttributeSet* AttrSet = ASC->GetSet<UCNUnitAttributeSet>();
	if (AttrSet)
	{
		CachedHP = AttrSet->GetHP();
		CachedMaxHP = AttrSet->GetMaxHP();
		UpdateHPBar();

		CachedActionGauge = AttrSet->GetActionGauge();
		CachedMaxActionGauge = AttrSet->GetMaxActionGauge();
		UpdateActionGaugeBar();
	}

	// 소울 카운트 구독 (아군만)
	if (InUnit->IsAlly())
	{
		InUnit->OnSoulCountChanged.AddDynamic(this, &UCNUW_UnitStatus::OnSoulCountChanged);
		CachedSoulCount = InUnit->GetSoulCount();
		UpdateSoulBar();
	}
	else if (SoulBar)
	{
		SoulBar->SetVisibility(ESlateVisibility::Collapsed);
	}
}

/*--------------------------------------------
	Override Functions
--------------------------------------------*/

void UCNUW_UnitStatus::NativeDestruct()
{
	// ASC 델리게이트 해제 (댕글링 포인터 방지)
	if (OwnerUnit.IsValid())
	{
		if (UAbilitySystemComponent* ASC = OwnerUnit->GetAbilitySystemComponent())
		{
			ASC->GetGameplayAttributeValueChangeDelegate(UCNUnitAttributeSet::GetHPAttribute())
			    .RemoveAll(this);
			ASC->GetGameplayAttributeValueChangeDelegate(UCNUnitAttributeSet::GetMaxHPAttribute())
			    .RemoveAll(this);
			ASC->GetGameplayAttributeValueChangeDelegate(UCNUnitAttributeSet::GetActionGaugeAttribute())
			    .RemoveAll(this);
			ASC->GetGameplayAttributeValueChangeDelegate(UCNUnitAttributeSet::GetMaxActionGaugeAttribute())
			    .RemoveAll(this);
		}

		OwnerUnit->OnSoulCountChanged.RemoveAll(this);
	}

	Super::NativeDestruct();
}

/*--------------------------------------------
	ASC Callbacks
--------------------------------------------*/

void UCNUW_UnitStatus::OnHPChanged(const FOnAttributeChangeData& ChangeData)
{
	CachedHP = ChangeData.NewValue;
	UpdateHPBar();
}

void UCNUW_UnitStatus::OnMaxHPChanged(const FOnAttributeChangeData& ChangeData)
{
	CachedMaxHP = ChangeData.NewValue;
	UpdateHPBar();
}

/*--------------------------------------------
	Internal Logic
--------------------------------------------*/

void UCNUW_UnitStatus::UpdateHPBar()
{
	const float Percent = (CachedMaxHP > 0.0f) ? FMath::Clamp(CachedHP / CachedMaxHP, 0.0f, 1.0f) : 0.0f;

	if (HPBar)
	{
		HPBar->SetPercent(Percent);
	}

	if (Text_HP)
	{
		Text_HP->SetText(FText::FromString(FString::Printf(TEXT("%.0f / %.0f"), CachedHP, CachedMaxHP)));
	}
}

/*--------------------------------------------
	ASC Callbacks - ActionGauge
--------------------------------------------*/

void UCNUW_UnitStatus::OnActionGaugeChanged(const FOnAttributeChangeData& ChangeData)
{
	CachedActionGauge = ChangeData.NewValue;
	UpdateActionGaugeBar();
}

void UCNUW_UnitStatus::OnMaxActionGaugeChanged(const FOnAttributeChangeData& ChangeData)
{
	CachedMaxActionGauge = ChangeData.NewValue;
	UpdateActionGaugeBar();
}

void UCNUW_UnitStatus::UpdateActionGaugeBar()
{
	const float Percent = (CachedMaxActionGauge > 0.0f)
		? FMath::Clamp(CachedActionGauge / CachedMaxActionGauge, 0.0f, 1.0f)
		: 0.0f;

	if (ActionGaugeBar)
	{
		ActionGaugeBar->SetPercent(Percent);
	}
}

/*--------------------------------------------
	Soul Callbacks
--------------------------------------------*/

void UCNUW_UnitStatus::OnSoulCountChanged(ACNUnit* Unit, int32 NewCount)
{
	CachedSoulCount = NewCount;
	UpdateSoulBar();
}

void UCNUW_UnitStatus::UpdateSoulBar()
{
	if (SoulBar && OwnerUnit.IsValid())
	{
		const float Threshold = static_cast<float>(OwnerUnit->GetSoulRewardThreshold());
		SoulBar->SetPercent((Threshold > 0.0f) ? FMath::Clamp(CachedSoulCount / Threshold, 0.0f, 1.0f) : 0.0f);
	}
}