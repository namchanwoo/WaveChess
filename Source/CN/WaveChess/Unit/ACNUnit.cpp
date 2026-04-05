// Copyright CN Project. All Rights Reserved.

#include "WaveChess/Unit/ACNUnit.h"

#include "Components/CapsuleComponent.h"
#include "Components/SkeletalMeshComponent.h"
#include "Components/SceneComponent.h"
#include "Components/WidgetComponent.h"
#include "PhysicalMaterials/PhysicalMaterial.h"
#include "WaveChess/GAS/UCNAbilitySystemComponent.h"
#include "WaveChess/GAS/UCNUnitAttributeSet.h"
#include "WaveChess/GAS/UCNAbilitySet.h"
#include "WaveChess/GAS/Effects/UCNGameplayEffect_Damage.h"
#include "WaveChess/Unit/UCNUnitDefinition.h"
#include "WaveChess/GAS/UCNSoulRewardPool.h"
#include "WaveChess/Core/CNGameplayTags.h"
#include "WaveChess/UI/UCNUW_UnitStatus.h"
#include "Components/DecalComponent.h"
#include "Components/StaticMeshComponent.h"
#include "GLSMacroses.h"

DEFINE_LOG_CATEGORY_STATIC(LogCNUnit, Log, All);

ACNUnit::ACNUnit()
{
	PrimaryActorTick.bCanEverTick = false;

	// 캡슐 바디 (루트) — Chaos Physics, 크기는 BP에서 설정
	CapsuleBody = CreateDefaultSubobject<UCapsuleComponent>(TEXT("CapsuleBody"));
	RootComponent = CapsuleBody;
	CapsuleBody->InitCapsuleSize(34.0f, 88.0f);
	CapsuleBody->SetCollisionEnabled(ECollisionEnabled::QueryAndPhysics);
	CapsuleBody->SetCollisionObjectType(ECC_Pawn);
	CapsuleBody->SetCollisionResponseToAllChannels(ECR_Ignore);
	CapsuleBody->SetCollisionResponseToChannel(ECC_WorldStatic, ECR_Block);
	CapsuleBody->SetCollisionResponseToChannel(ECC_WorldDynamic, ECR_Block);
	CapsuleBody->SetCollisionResponseToChannel(ECC_Pawn, ECR_Block);
	CapsuleBody->SetSimulatePhysics(false);
	CapsuleBody->SetEnableGravity(false);
	CapsuleBody->BodyInstance.bLockZTranslation = true;
	CapsuleBody->BodyInstance.bLockXRotation = true;
	CapsuleBody->BodyInstance.bLockYRotation = true;
	CapsuleBody->BodyInstance.bLockZRotation = true;
	CapsuleBody->SetNotifyRigidBodyCollision(true);
	CapsuleBody->BodyInstance.bUseCCD = true; // 고속 이동 시 벽 관통 방지

	// 비주얼 루트 (BP에서 메시/위젯 부착용)
	SceneRoot = CreateDefaultSubobject<USceneComponent>(TEXT("SceneRoot"));
	SceneRoot->SetupAttachment(CapsuleBody);

	SkeletalMeshComp = CreateDefaultSubobject<USkeletalMeshComponent>(TEXT("SkeletalMeshComp"));
	SkeletalMeshComp->SetupAttachment(SceneRoot);

	StatusWidgetComp = CreateDefaultSubobject<UWidgetComponent>(TEXT("StatusWidgetComp"));
	StatusWidgetComp->SetupAttachment(SceneRoot);
	StatusWidgetComp->SetRelativeLocation(FVector(0.0f, 0.0f, 120.0f));
	StatusWidgetComp->SetWidgetSpace(EWidgetSpace::Screen);
	StatusWidgetComp->SetDrawAtDesiredSize(true);

	AbilitySystemComp = CreateDefaultSubobject<UCNAbilitySystemComponent>(TEXT("AbilitySystemComp"));

	// 슬링샷 파워 서클 데칼 (하향 투영, 기본 숨김)
	SlingshotDecalComp = CreateDefaultSubobject<UDecalComponent>(TEXT("SlingshotDecalComp"));
	SlingshotDecalComp->SetupAttachment(RootComponent);
	SlingshotDecalComp->SetRelativeRotation(FRotator(-90.0f, 0.0f, 0.0f));
	SlingshotDecalComp->DecalSize = FVector(200.0f, 500.0f, 500.0f);
	SlingshotDecalComp->SetVisibility(false);

	// 슬링샷 에너지 밴드 (Plane 메시, 절대 트랜스폼, 기본 숨김)
	SlingshotBandComp = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("SlingshotBandComp"));
	SlingshotBandComp->SetupAttachment(RootComponent);
	SlingshotBandComp->SetUsingAbsoluteLocation(true);
	SlingshotBandComp->SetUsingAbsoluteRotation(true);
	SlingshotBandComp->SetUsingAbsoluteScale(true);
	SlingshotBandComp->SetVisibility(false);
	SlingshotBandComp->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	SlingshotBandComp->SetCastShadow(false);
	static ConstructorHelpers::FObjectFinder<UStaticMesh> PlaneFinder(
		TEXT("/Engine/BasicShapes/Plane.Plane"));
	if (PlaneFinder.Succeeded())
	{
		SlingshotBandComp->SetStaticMesh(PlaneFinder.Object);
	}
}

/*--------------------------------------------
	Override Functions
--------------------------------------------*/

void ACNUnit::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	GetWorldTimerManager().ClearTimer(SlingshotStopTimerHandle);

	if (AbilitySystemComp)
	{
		AbilitySystemComp->RegisterGameplayTagEvent(TAG_CN_State_Dead, EGameplayTagEventType::NewOrRemoved)
		                 .RemoveAll(this);
	}

	if (CapsuleBody)
	{
		CapsuleBody->OnComponentHit.RemoveDynamic(this, &ACNUnit::OnUnitPhysicsHit);
	}

	Super::EndPlay(EndPlayReason);
}

/*--------------------------------------------
	IAbilitySystemInterface
--------------------------------------------*/

UAbilitySystemComponent* ACNUnit::GetAbilitySystemComponent() const
{
	return AbilitySystemComp;
}

/*--------------------------------------------
	Initialization
--------------------------------------------*/

void ACNUnit::InitializeAbilities(FGameplayTag FactionTag)
{
	if (bAbilitiesInitialized)
	{
		GLS_LOG(LogCNUnit, Warning, TEXT("[%s] InitializeAbilities 중복 호출 — 무시"), *GetName());
		return;
	}

	if (!AbilitySystemComp)
	{
		GLS_LOG(LogCNUnit, Error, TEXT("[%s] ASC nullptr — 초기화 불가"), *GetName());
		return;
	}

	// UnitDef 물리 속성 적용 (질량, 감쇠, 반발, 마찰)
	ApplyPhysicsConfig();

	// 1. ASC 초기화
	AbilitySystemComp->InitAbilityActorInfo(this, this);

	// 2. AbilitySet 부여 (AttributeSet 초기화 GE + GA)
	if (UnitDef && UnitDef->AbilitySet)
	{
		UnitDef->AbilitySet->GiveToAbilitySystem(AbilitySystemComp, GrantedHandles);
	}
	else
	{
		GLS_LOG(LogCNUnit, Warning, TEXT("[%s] UnitDef 또는 AbilitySet nullptr — GAS 부여 생략"), *GetName());
	}

	// 3. 진영 + 유닛 고유 태그 부여
	AbilitySystemComp->AddLooseGameplayTag(FactionTag);
	if (UnitDef)
	{
		AbilitySystemComp->AddLooseGameplayTags(UnitDef->UnitTags);
	}

	// 4. Dead 태그 이벤트 구독
	AbilitySystemComp->RegisterGameplayTagEvent(TAG_CN_State_Dead, EGameplayTagEventType::NewOrRemoved)
	                 .AddUObject(this, &ACNUnit::OnDeadTagChanged);

	// 5. 물리 충돌 이벤트 바인딩
	CapsuleBody->OnComponentHit.AddDynamic(this, &ACNUnit::OnUnitPhysicsHit);

	bAbilitiesInitialized = true;

	// 7. 물리 시뮬레이션 상시 활성화 (충돌 시 자연스럽게 밀리기 위해)
	CapsuleBody->SetSimulatePhysics(true);
	CapsuleBody->SetPhysicsLinearVelocity(FVector::ZeroVector);

	// 8. 상태 위젯 초기화 (ASC 준비 후)
	SetupStatusWidget();
}

/*--------------------------------------------
	Physics Config
--------------------------------------------*/

void ACNUnit::ApplyPhysicsConfig()
{
	if (!UnitDef || !CapsuleBody)
	{
		return;
	}

	const FCNUnitPhysicsConfig& Config = UnitDef->PhysicsConfig;

	// 질량 설정 (충돌 시 밀어내기 차등)
	CapsuleBody->BodyInstance.bOverrideMass = true;
	CapsuleBody->BodyInstance.SetMassOverride(Config.Mass);

	// 감쇠 설정 (빙판 마찰 / 감속)
	CapsuleBody->SetLinearDamping(Config.LinearDamping);
	CapsuleBody->SetAngularDamping(100.0f);

	// 물리 재질 생성 및 적용 (반발 + 마찰)
	UPhysicalMaterial* PhysMat = NewObject<UPhysicalMaterial>(this);
	PhysMat->Restitution = Config.Restitution;
	PhysMat->bOverrideRestitutionCombineMode = true;
	PhysMat->RestitutionCombineMode = EFrictionCombineMode::Max;
	PhysMat->Friction = Config.Friction;
	PhysMat->bOverrideFrictionCombineMode = true;
	PhysMat->FrictionCombineMode = EFrictionCombineMode::Min;
	CapsuleBody->SetPhysMaterialOverride(PhysMat);
}

float ACNUnit::GetCollisionRadius() const
{
	return CapsuleBody ? CapsuleBody->GetScaledCapsuleRadius() : 34.0f;
}

void ACNUnit::SetFacingDirection(const FVector& Direction)
{
	if (Direction.IsNearlyZero() || !SceneRoot)
	{
		return;
	}

	const FRotator TargetRot = FRotator(0.0f, Direction.Rotation().Yaw, 0.0f);
	SceneRoot->SetWorldRotation(TargetRot);
}

/*--------------------------------------------
	Placement
--------------------------------------------*/

void ACNUnit::PlaceAtPosition(FVector WorldPosition)
{
	CapsuleBody->SetSimulatePhysics(false);
	CapsuleBody->SetPhysicsLinearVelocity(FVector::ZeroVector);
	SetActorLocation(WorldPosition);
	bIsSliding = false;
}

void ACNUnit::RemoveFromArena()
{
	CapsuleBody->SetSimulatePhysics(false);
	CapsuleBody->SetPhysicsLinearVelocity(FVector::ZeroVector);
	SetActorHiddenInGame(true);
	SetActorEnableCollision(false);
	bIsSliding = false;

	GetWorldTimerManager().ClearTimer(SlingshotStopTimerHandle);
}

/*--------------------------------------------
	Slingshot
--------------------------------------------*/

void ACNUnit::LaunchSlingshot(FVector Direction, float Power)
{
	if (bIsSliding)
	{
		GLS_LOG(LogCNUnit, Warning, TEXT("[%s] LaunchSlingshot 무시 — 이미 슬라이딩 중"), *GetName());
		return;
	}

	bIsSliding = true;

	CapsuleBody->SetSimulatePhysics(true);
	CapsuleBody->SetPhysicsLinearVelocity(FVector::ZeroVector);

	// bVelChange=true → 질량 무관 속도 직접 적용
	const FVector Impulse = Direction.GetSafeNormal() * Power;
	CapsuleBody->AddImpulse(Impulse, NAME_None, true);
	if (AbilitySystemComp)
	{
		AbilitySystemComp->AddLooseGameplayTag(TAG_CN_State_Moving);
	}

	// 정지 감지 타이머 시작 (50ms 주기)
	GetWorldTimerManager().SetTimer(
		SlingshotStopTimerHandle, this, &ACNUnit::CheckSlingshotStop, 0.05f, true, 0.2f);
}

bool ACNUnit::IsSliding() const
{
	return bIsSliding;
}

/*--------------------------------------------
	Slingshot Visual
--------------------------------------------*/

void ACNUnit::ShowSlingshotAiming()
{
	// 오버레이 오라
	if (SlingshotAuraMaterial && SkeletalMeshComp)
	{
		SkeletalMeshComp->SetOverlayMaterial(SlingshotAuraMaterial);
	}

	// 파워 서클 데칼
	if (SlingshotDecalComp)
	{
		if (SlingshotDecalMaterial)
		{
			SlingshotDecalComp->SetDecalMaterial(SlingshotDecalMaterial);
		}
		const float MaxDist = UnitDef ? UnitDef->PhysicsConfig.MaxTravelDistance : 1000.0f;
		const float DecalRadius = MaxDist * 0.2f;
		SlingshotDecalComp->DecalSize = FVector(200.0f, DecalRadius, DecalRadius);
		SlingshotDecalComp->SetVisibility(true);
	}

	// 에너지 밴드 (UpdateSlingshotBand에서 위치 설정 후 보임)
	if (SlingshotBandComp && SlingshotBandMaterial)
	{
		SlingshotBandComp->SetMaterial(0, SlingshotBandMaterial);
	}
}

void ACNUnit::HideSlingshotAiming()
{
	if (SkeletalMeshComp)
	{
		SkeletalMeshComp->SetOverlayMaterial(nullptr);
	}

	if (SlingshotDecalComp)
	{
		SlingshotDecalComp->SetVisibility(false);
	}

	if (SlingshotBandComp)
	{
		SlingshotBandComp->SetVisibility(false);
	}
}

void ACNUnit::UpdateSlingshotDecal(const FVector& LaunchDir)
{
	if (!SlingshotDecalComp || !SlingshotDecalComp->IsVisible())
	{
		return;
	}

	// 데칼 회전: -90 Pitch(하향 투영) + 발사 방향 Yaw
	// 화살표가 UV +Y 방향이므로 Yaw 오프셋 조정 필요 시 +90.0f 변경
	const float DirYaw = LaunchDir.Rotation().Yaw;
	SlingshotDecalComp->SetWorldRotation(FRotator(-90.0f, DirYaw + 90.0f, 0.0f));
}

void ACNUnit::UpdateSlingshotBand(const FVector& MouseWorldPos)
{
	if (!SlingshotBandComp)
	{
		return;
	}

	const FVector UnitPos = GetActorLocation();
	const FVector ToMouse = MouseWorldPos - UnitPos;
	const float Distance = ToMouse.Size2D();

	if (Distance < 10.0f)
	{
		SlingshotBandComp->SetVisibility(false);
		return;
	}

	SlingshotBandComp->SetVisibility(true);

	const FVector Dir2D = FVector(ToMouse.X, ToMouse.Y, 0.0f).GetSafeNormal();
	const FVector MidPoint = (UnitPos + MouseWorldPos) * 0.5f;

	// Plane 기본 크기 100x100, Scale로 스트레칭
	constexpr float BandWidth = 30.0f;
	SlingshotBandComp->SetWorldLocation(FVector(MidPoint.X, MidPoint.Y, UnitPos.Z + 3.0f));
	SlingshotBandComp->SetWorldRotation(FRotationMatrix::MakeFromX(Dir2D).Rotator());
	SlingshotBandComp->SetWorldScale3D(FVector(Distance / 100.0f, BandWidth / 100.0f, 1.0f));
}

/*--------------------------------------------
	Combat Query
--------------------------------------------*/

bool ACNUnit::IsDead() const
{
	return AbilitySystemComp && AbilitySystemComp->HasMatchingGameplayTag(TAG_CN_State_Dead);
}

bool ACNUnit::IsAlly() const
{
	return AbilitySystemComp && AbilitySystemComp->HasMatchingGameplayTag(TAG_CN_Faction_Ally);
}

bool ACNUnit::IsEnemy() const
{
	return AbilitySystemComp && AbilitySystemComp->HasMatchingGameplayTag(TAG_CN_Faction_Enemy);
}

const UCNUnitAttributeSet* ACNUnit::GetAttributeSet() const
{
	if (!AbilitySystemComp)
	{
		return nullptr;
	}
	return AbilitySystemComp->GetSet<UCNUnitAttributeSet>();
}

/*--------------------------------------------
	Internal Logic
--------------------------------------------*/

void ACNUnit::OnDeadTagChanged(const FGameplayTag CallbackTag, int32 NewCount)
{
	if (NewCount > 0)
	{
		GLS_LOG(LogCNUnit, Log, TEXT("[%s] Dead 태그 부여됨 — Death GA에서 애니메이션 후 제거 예정"), *GetName());
	}
}

void ACNUnit::SetupStatusWidget()
{
	if (!StatusWidgetComp)
	{
		return;
	}

	UCNUW_UnitStatus* StatusWidget = Cast<UCNUW_UnitStatus>(StatusWidgetComp->GetWidget());
	if (StatusWidget)
	{
		StatusWidget->InitFromUnit(this);
	}
}

void ACNUnit::CheckSlingshotStop()
{
	if (!CapsuleBody)
	{
		return;
	}

	const FVector Velocity = CapsuleBody->GetPhysicsLinearVelocity();
	const float Speed = Velocity.Size();
	const float Threshold = UnitDef ? UnitDef->PhysicsConfig.StopSpeedThreshold : 30.0f;

	if (Speed > Threshold)
	{
		// 슬라이딩 중 이동 방향으로 비주얼 회전
		if (SceneRoot)
		{
			const FRotator TargetRot = FRotator(0.0f, Velocity.GetSafeNormal2D().Rotation().Yaw, 0.0f);
			const FRotator CurrentRot = SceneRoot->GetComponentRotation();
			const FRotator SmoothRot = FMath::RInterpTo(CurrentRot, TargetRot, 0.05f, 15.0f);
			SceneRoot->SetWorldRotation(FRotator(0.0f, SmoothRot.Yaw, 0.0f));
		}
	}
	else
	{
		// 정지 — 물리는 유지, 속도만 0 (다른 유닛 충돌 시 자연스럽게 밀리기 위해)
		CapsuleBody->SetPhysicsLinearVelocity(FVector::ZeroVector);
		bIsSliding = false;

		if (AbilitySystemComp)
		{
			AbilitySystemComp->RemoveLooseGameplayTag(TAG_CN_State_Moving);
		}

		GetWorldTimerManager().ClearTimer(SlingshotStopTimerHandle);
		CollisionCooldownMap.Reset();
		OnSlingshotStopped.Broadcast(this);
	}
}

/*--------------------------------------------
	Collision
--------------------------------------------*/

void ACNUnit::OnUnitPhysicsHit(UPrimitiveComponent* HitComp, AActor* OtherActor,
                               UPrimitiveComponent* OtherComp, FVector NormalImpulse, const FHitResult& Hit)
{
	if (!OtherActor || IsDead())
	{
		return;
	}

	// 유닛-유닛 충돌 데미지
	ACNUnit* OtherUnit = Cast<ACNUnit>(OtherActor);
	if (OtherUnit && !OtherUnit->IsDead())
	{
		// 쿨다운 체크 (물리 엔진 다중 콜백 방지)
		if (IsCollisionOnCooldown(OtherActor))
		{
			return;
		}
		RegisterCollisionCooldown(OtherActor);

		// 이 유닛이 상대에게 가하는 데미지 (단방향 — 상대 콜백에서 반대 방향 처리)
		const UCNUnitAttributeSet* MyAttr = GetAttributeSet();
		const UCNUnitAttributeSet* OtherAttr = OtherUnit->GetAttributeSet();

		if (MyAttr && OtherAttr)
		{
			const float DamageToOther = FMath::Max(1.0f, MyAttr->GetATK() - OtherAttr->GetDEF());
			ApplyCollisionDamage(OtherUnit, DamageToOther);
		}

		// AttackHit 이벤트 (메커니즘 트리거용)
		if (AbilitySystemComp)
		{
			FGameplayEventData Payload;
			Payload.EventTag = TAG_CN_Event_AttackHit;
			Payload.Instigator = this;
			Payload.Target = OtherUnit;
			AbilitySystemComp->HandleGameplayEvent(TAG_CN_Event_AttackHit, &Payload);
		}
	}
}

bool ACNUnit::IsCollisionOnCooldown(AActor* OtherActor) const
{
	if (const double* LastTime = CollisionCooldownMap.Find(OtherActor))
	{
		const float Cooldown = UnitDef ? UnitDef->PhysicsConfig.CollisionCooldownTime : 0.1f;
		return (GetWorld()->GetTimeSeconds() - *LastTime) < Cooldown;
	}
	return false;
}

void ACNUnit::RegisterCollisionCooldown(AActor* OtherActor)
{
	CollisionCooldownMap.FindOrAdd(OtherActor) = GetWorld()->GetTimeSeconds();
}

void ACNUnit::ApplyCollisionDamage(ACNUnit* Target, float DamageAmount)
{
	if (!Target || DamageAmount <= 0.0f || !AbilitySystemComp)
	{
		return;
	}

	UAbilitySystemComponent* TargetASC = Target->GetAbilitySystemComponent();
	if (!TargetASC)
	{
		return;
	}

	// GA 컨텍스트 없이 직접 GE 적용
	FGameplayEffectContextHandle Context = AbilitySystemComp->MakeEffectContext();
	Context.AddSourceObject(this);

	const TSubclassOf<UGameplayEffect> DamageGE = UCNGameplayEffect_Damage::StaticClass();
	FGameplayEffectSpecHandle SpecHandle = AbilitySystemComp->MakeOutgoingSpec(DamageGE, 1, Context);

	if (SpecHandle.IsValid())
	{
		SpecHandle.Data->SetSetByCallerMagnitude(TAG_CN_Data_Damage, DamageAmount);
		AbilitySystemComp->ApplyGameplayEffectSpecToTarget(*SpecHandle.Data.Get(), TargetASC);
	}
}

/*--------------------------------------------
	Soul Reward
--------------------------------------------*/

void ACNUnit::AddSoulCount(int32 Amount)
{
	SoulCount += Amount;
	OnSoulCountChanged.Broadcast(this, SoulCount);

	if (SoulCount >= SoulRewardThreshold)
	{
		SoulCount -= SoulRewardThreshold;
		OnSoulCountChanged.Broadcast(this, SoulCount);
		OnSoulRewardReady.Broadcast(this);
	}
}

void ACNUnit::ApplySoulReward(const FCNSoulReward& SelectedReward)
{
	if (!AbilitySystemComp || !SelectedReward.RewardAbility)
	{
		UE_LOG(LogCNUnit, Error, TEXT("[%s] ApplySoulReward 실패 — ASC 또는 RewardAbility nullptr"), *GetName());
		return;
	}

	FCNSoulRewardGrantedHandle GrantedHandle;
	GrantedHandle.RewardData = SelectedReward;

	// GA 부여
	FGameplayAbilitySpec AbilitySpec(SelectedReward.RewardAbility, 1, INDEX_NONE, this);
	GrantedHandle.AbilityHandle = AbilitySystemComp->GiveAbility(AbilitySpec);

	// 즉시 보상 GA 트리거 (AbilityTriggers에 SoulRewardGranted 설정된 GA만 자동 실행)
	FGameplayEventData EventData;
	EventData.EventTag = TAG_CN_Event_SoulRewardGranted;
	EventData.Instigator = this;
	EventData.Target = this;
	AbilitySystemComp->HandleGameplayEvent(TAG_CN_Event_SoulRewardGranted, &EventData);

	GrantedRewards.Add(GrantedHandle);
}
