// Copyright CN Project. All Rights Reserved.

#include "WaveChess/Core/ACNPlayerController.h"

#include "EnhancedInputComponent.h"
#include "EnhancedInputSubsystems.h"
#include "WaveChess/Core/UCNBattleSubsystem.h"
#include "WaveChess/Core/CNGameplayTags.h"
#include "WaveChess/Unit/ACNUnit.h"
#include "WaveChess/Unit/UCNUnitDefinition.h"
#include "WaveChess/GAS/UCNUnitAttributeSet.h"
#include "AbilitySystemComponent.h"
#include "DrawDebugHelpers.h"
#include "Materials/MaterialParameterCollectionInstance.h"
#include "GLSMacroses.h"

DEFINE_LOG_CATEGORY_STATIC(LogCNPC, Log, All);

ACNPlayerController::ACNPlayerController()
{
	bShowMouseCursor = true;
	bEnableClickEvents = true;
}

/*--------------------------------------------
	Override Functions
--------------------------------------------*/

void ACNPlayerController::BeginPlay()
{
	Super::BeginPlay();

	if (!IA_SlingshotDrag || !IMC_Slingshot)
	{
		GLS_LOG(LogCNPC, Error, TEXT("[ACNPlayerController] IA_SlingshotDrag 또는 IMC_Slingshot 미설정"));
		return;
	}

	if (UEnhancedInputLocalPlayerSubsystem* InputSubsystem = ULocalPlayer::GetSubsystem<UEnhancedInputLocalPlayerSubsystem>(GetLocalPlayer()))
	{
		InputSubsystem->AddMappingContext(IMC_Slingshot, 1);
	}
}

void ACNPlayerController::SetupInputComponent()
{
	Super::SetupInputComponent();

	UEnhancedInputComponent* EIC = Cast<UEnhancedInputComponent>(InputComponent);
	if (!EIC)
	{
		return;
	}

	// 좌클릭 드래그: Started → Triggered → Completed
	if (IA_SlingshotDrag)
	{
		EIC->BindAction(IA_SlingshotDrag, ETriggerEvent::Started, this, &ACNPlayerController::OnSlingshotStarted);
		EIC->BindAction(IA_SlingshotDrag, ETriggerEvent::Completed, this, &ACNPlayerController::OnSlingshotReleased);
	}

	// 우클릭 취소
	if (IA_SlingshotCancel)
	{
		EIC->BindAction(IA_SlingshotCancel, ETriggerEvent::Started, this, &ACNPlayerController::OnSlingshotCanceled);
	}
}

void ACNPlayerController::PlayerTick(float DeltaTime)
{
	Super::PlayerTick(DeltaTime);

	// Aiming 중: 유닛 방향 회전 + 비주얼 업데이트 + 궤적 미리보기
	if (SlingshotState == ECNSlingshotState::Aiming && SelectedUnit)
	{
		FVector MouseWorldPos;
		if (ProjectMouseToXYPlane(MouseWorldPos, DragStartWorldPos.Z))
		{
			const FVector DragVector = MouseWorldPos - DragStartWorldPos;
			const float DragDistance = DragVector.Size2D();

			if (DragDistance >= MinDragDistance)
			{
				const FVector LaunchDir = -DragVector.GetSafeNormal2D();
				SelectedUnit->SetFacingDirection(LaunchDir);

				const float PowerAlpha = CalculatePowerAlpha(DragDistance);

				UpdateSlingshotMPC(PowerAlpha, true);
				SelectedUnit->UpdateSlingshotDecal(LaunchDir);
				SelectedUnit->UpdateSlingshotBand(MouseWorldPos);
			}
			else
			{
				UpdateSlingshotMPC(0.0f, true);
				SelectedUnit->UpdateSlingshotBand(MouseWorldPos);
			}

			UpdateTrajectoryPreview(MouseWorldPos);
		}
	}
}

/*--------------------------------------------
	Slingshot Input
--------------------------------------------*/

void ACNPlayerController::OnSlingshotStarted()
{
	// 이미 Aiming 중이면 무시
	if (SlingshotState != ECNSlingshotState::Idle)
	{
		return;
	}

	// 마우스 아래 유닛 히트 테스트
	FHitResult HitResult;
	if (!GetHitResultUnderCursor(ECC_Pawn, false, HitResult))
	{
		return;
	}

	ACNUnit* ClickedUnit = Cast<ACNUnit>(HitResult.GetActor());
	if (!ClickedUnit)
	{
		return;
	}

	// 유효성 검증 (아군 + ActionReady + 생존 + 정지)
	if (!ClickedUnit->IsAlly())
	{
		return;
	}

	UAbilitySystemComponent* ASC = ClickedUnit->GetAbilitySystemComponent();
	if (!ASC || !ASC->HasMatchingGameplayTag(TAG_CN_State_ActionReady))
	{
		return;
	}

	if (ClickedUnit->IsDead() || ClickedUnit->IsSliding())
	{
		return;
	}

	// Aiming 모드 진입
	SlingshotState = ECNSlingshotState::Aiming;
	SelectedUnit = ClickedUnit;
	DragStartWorldPos = ClickedUnit->GetActorLocation();

	// 슬링샷 비주얼 활성화
	SelectedUnit->ShowSlingshotAiming();
	UpdateSlingshotMPC(0.0f, true);
}

void ACNPlayerController::OnSlingshotReleased()
{
	if (SlingshotState != ECNSlingshotState::Aiming || !SelectedUnit)
	{
		ResetSlingshotState();
		return;
	}

	// 현재 마우스 위치 → 월드 좌표
	FVector MouseWorldPos;
	if (!ProjectMouseToXYPlane(MouseWorldPos, DragStartWorldPos.Z))
	{
		ResetSlingshotState();
		return;
	}

	// 드래그 벡터 (유닛 → 마우스 = 당기는 방향)
	const FVector DragVector = MouseWorldPos - DragStartWorldPos;
	const float DragDistance = DragVector.Size2D();

	// 최소 드래그 미만 → 취소
	if (DragDistance < MinDragDistance)
	{
		ResetSlingshotState();
		return;
	}

	// 발사 방향 = 드래그 반대 방향
	const FVector LaunchDir = -DragVector.GetSafeNormal2D();

	// UnitDef → MaxTravelDistance (유닛별 최대 이동 거리)
	float UnitMaxDistance = 1000.0f;
	float UnitDamping = 2.0f;
	if (const UCNUnitDefinition* UnitDef = SelectedUnit->GetUnitDefinition())
	{
		UnitMaxDistance = UnitDef->PhysicsConfig.MaxTravelDistance;
		UnitDamping = UnitDef->PhysicsConfig.LinearDamping;
	}

	// 드래그 거리 → 이동 거리 (MinDrag~MaxDrag → 0~MaxTravelDistance)
	const float PowerAlpha = CalculatePowerAlpha(DragDistance);
	const float DesiredDistance = FMath::Lerp(0.0f, UnitMaxDistance, PowerAlpha);

	// 이동 거리 → 발사 속도 변환 (물리 공식: 거리 = 속도 / 감쇠)
	const float LaunchVelocity = DesiredDistance * FMath::Max(UnitDamping, 0.1f);

	// 게이지 리셋 (ActionGauge = 0, ActionReady 태그 제거)
	if (UAbilitySystemComponent* ASC = SelectedUnit->GetAbilitySystemComponent())
	{
		ASC->ApplyModToAttribute(UCNUnitAttributeSet::GetActionGaugeAttribute(), EGameplayModOp::Override, 0.0f);
		ASC->RemoveLooseGameplayTag(TAG_CN_State_ActionReady);
	}

	// 발사!
	SelectedUnit->LaunchSlingshot(LaunchDir, LaunchVelocity);
	ResetSlingshotState();
}

void ACNPlayerController::OnSlingshotCanceled()
{
	if (SlingshotState != ECNSlingshotState::Aiming)
	{
		return;
	}

	ResetSlingshotState();
}

void ACNPlayerController::ResetSlingshotState()
{
	// 비주얼 정리 (SelectedUnit이 nullptr 되기 전에)
	if (SelectedUnit)
	{
		SelectedUnit->HideSlingshotAiming();
	}
	UpdateSlingshotMPC(0.0f, false);
	ClearTrajectoryPreview();

	SlingshotState = ECNSlingshotState::Idle;
	SelectedUnit = nullptr;
	DragStartWorldPos = FVector::ZeroVector;
}

/*--------------------------------------------
	Projection
--------------------------------------------*/

bool ACNPlayerController::ProjectMouseToXYPlane(FVector& OutWorldPos, float TargetZ) const
{
	FVector WorldLoc, WorldDir;
	if (!DeprojectMousePositionToWorld(WorldLoc, WorldDir))
	{
		return false;
	}

	// Ray와 Z=TargetZ 평면의 교차점 계산
	if (FMath::IsNearlyZero(WorldDir.Z))
	{
		return false;
	}

	const float T = (TargetZ - WorldLoc.Z) / WorldDir.Z;
	if (T < 0.0f)
	{
		return false;
	}

	OutWorldPos = WorldLoc + WorldDir * T;
	return true;
}

/*--------------------------------------------
	Trajectory Preview
--------------------------------------------*/

void ACNPlayerController::UpdateTrajectoryPreview(const FVector& MouseWorldPos)
{
	if (!SelectedUnit)
	{
		return;
	}

	UWorld* World = GetWorld();
	if (!World)
	{
		return;
	}

	const FVector DragVector = MouseWorldPos - DragStartWorldPos;
	const float DragDistance = DragVector.Size2D();

	if (DragDistance < MinDragDistance)
	{
		return;
	}

	const FVector LaunchDir = -DragVector.GetSafeNormal2D();

	float UnitMaxDistance = 1000.0f;
	if (const UCNUnitDefinition* UnitDef = SelectedUnit->GetUnitDefinition())
	{
		UnitMaxDistance = UnitDef->PhysicsConfig.MaxTravelDistance;
	}

	const float PowerAlpha = CalculatePowerAlpha(DragDistance);
	const float DesiredDistance = FMath::Lerp(0.0f, UnitMaxDistance, PowerAlpha);

	// 궤적 시뮬레이션 (거리 기반, 벽+유닛 모두 반사)
	const float UnitRadius = SelectedUnit->GetCollisionRadius();
	const FCollisionShape SweepShape = FCollisionShape::MakeSphere(UnitRadius);

	FCollisionQueryParams QueryParams;
	QueryParams.AddIgnoredActor(SelectedUnit);

	FVector CurrentPos = DragStartWorldPos;
	FVector CurrentDir = LaunchDir;
	float RemainingDist = DesiredDistance;

	// 드래그 라인 그리기 (유닛 → 마우스, 얇은 보조선)
	DrawDebugLine(World, DragStartWorldPos, MouseWorldPos,
		FColor(150, 150, 150, 128), false, -1.0f, 0, 1.0f);

	for (int32 Bounce = 0; Bounce <= MaxPreviewBounces; ++Bounce)
	{
		if (RemainingDist < 5.0f)
		{
			break;
		}

		const FVector TraceEnd = CurrentPos + CurrentDir * RemainingDist;

		FHitResult Hit;
		const bool bHit = World->SweepSingleByChannel(
			Hit,
			CurrentPos,
			TraceEnd,
			FQuat::Identity,
			ECC_Pawn,
			SweepShape,
			QueryParams
		);

		if (bHit && Hit.bBlockingHit)
		{
			const float SegmentDist = FVector::Dist(CurrentPos, Hit.Location);

			// 히트 포인트까지 라인
			DrawDebugLine(World, CurrentPos, Hit.Location,
				TrajectoryColor, false, -1.0f, 0, TrajectoryThickness);

			// 유닛 히트 → 빨간 표시, 벽 히트 → 흰 표시
			const bool bIsUnit = Cast<ACNUnit>(Hit.GetActor()) != nullptr;
			DrawDebugSphere(World, Hit.Location, UnitRadius * 0.5f, 8,
				bIsUnit ? FColor::Red : FColor::White, false, -1.0f, 0, 1.5f);

			// 반사 계산 (벽이든 유닛이든 모두 반사)
			CurrentDir = FMath::GetReflectionVector(CurrentDir, Hit.ImpactNormal);
			CurrentDir.Z = 0.0f;
			CurrentDir.Normalize();
			CurrentPos = Hit.Location + CurrentDir * 1.0f;

			// 남은 거리 차감 + 바운스 에너지 손실
			RemainingDist -= SegmentDist;
			RemainingDist *= 0.7f;
		}
		else
		{
			// 끝까지 라인 (잔여 거리만큼)
			const FVector EndPos = CurrentPos + CurrentDir * RemainingDist;
			DrawDebugLine(World, CurrentPos, EndPos,
				TrajectoryColor, false, -1.0f, 0, TrajectoryThickness * 0.5f);
			break;
		}
	}
}

void ACNPlayerController::ClearTrajectoryPreview()
{
	// DrawDebugLine은 1프레임 지속이므로 별도 클리어 불필요
	// 향후 Niagara/Spline 전환 시 여기서 정리
}

/*--------------------------------------------
	Slingshot Visual
--------------------------------------------*/

void ACNPlayerController::UpdateSlingshotMPC(float PowerAlpha, bool bIsAiming)
{
	if (!CachedMPCInst)
	{
		if (!MPC_Slingshot)
		{
			return;
		}
		UWorld* World = GetWorld();
		if (!World)
		{
			return;
		}
		CachedMPCInst = World->GetParameterCollectionInstance(MPC_Slingshot);
	}

	if (!CachedMPCInst)
	{
		return;
	}

	static const FName NAME_PowerAlpha(TEXT("PowerAlpha"));
	static const FName NAME_IsAiming(TEXT("IsAiming"));

	CachedMPCInst->SetScalarParameterValue(NAME_PowerAlpha, PowerAlpha);
	CachedMPCInst->SetScalarParameterValue(NAME_IsAiming, bIsAiming ? 1.0f : 0.0f);
}

float ACNPlayerController::CalculatePowerAlpha(float DragDistance) const
{
	const float ClampedDrag = FMath::Min(DragDistance, MaxDragDistance);
	return FMath::Clamp(
		(ClampedDrag - MinDragDistance) / (MaxDragDistance - MinDragDistance), 0.0f, 1.0f);
}
