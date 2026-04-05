// Copyright CN Project. All Rights Reserved.

#include "WaveChess/Core/ACNCameraPawn.h"

#include "Camera/CameraComponent.h"
#include "Components/SphereComponent.h"
#include "GameFramework/FloatingPawnMovement.h"
#include "GameFramework/SpringArmComponent.h"
#include "EnhancedInputComponent.h"
#include "EnhancedInputSubsystems.h"
#include "GLSMacroses.h"

DEFINE_LOG_CATEGORY_STATIC(LogCNCamera, Log, All);

ACNCameraPawn::ACNCameraPawn()
{
	PrimaryActorTick.bCanEverTick = true;

	// 충돌 구체 (루트, 최소 크기)
	CollisionComp = CreateDefaultSubobject<USphereComponent>(TEXT("CollisionComp"));
	CollisionComp->InitSphereRadius(10.0f);
	CollisionComp->SetCollisionProfileName(UCollisionProfile::NoCollision_ProfileName);
	RootComponent = CollisionComp;

	// FloatingPawnMovement (DefaultPawn과 동일한 자유 비행)
	MovementComp = CreateDefaultSubobject<UFloatingPawnMovement>(TEXT("MovementComp"));
	MovementComp->UpdatedComponent = CollisionComp;

	// 스프링 암
	SpringArm = CreateDefaultSubobject<USpringArmComponent>(TEXT("SpringArm"));
	SpringArm->SetupAttachment(RootComponent);
	SpringArm->TargetArmLength = ZoomDefault;
	SpringArm->SetRelativeRotation(FRotator(-60.0f, 0.0f, 0.0f));
	SpringArm->bDoCollisionTest = false;
	SpringArm->bEnableCameraLag = true;
	SpringArm->CameraLagSpeed = 10.0f;
	SpringArm->bInheritPitch = false;
	SpringArm->bInheritRoll = false;
	SpringArm->bInheritYaw = true;

	// 카메라
	Camera = CreateDefaultSubobject<UCameraComponent>(TEXT("Camera"));
	Camera->SetupAttachment(SpringArm);

	TargetArmLength = SpringArm->TargetArmLength;
	SnapTargetYaw = 0.0f;
}

void ACNCameraPawn::BeginPlay()
{
	Super::BeginPlay();

	SpringArm->TargetArmLength = ZoomDefault;
	TargetArmLength = ZoomDefault;

	// WASD 속도 적용
	if (MovementComp)
	{
		MovementComp->MaxSpeed = CameraMoveSpeed;
	}

	// EnhancedInput 매핑 컨텍스트 등록
	if (const APlayerController* PC = Cast<APlayerController>(GetController()))
	{
		if (UEnhancedInputLocalPlayerSubsystem* InputSubsystem = ULocalPlayer::GetSubsystem<UEnhancedInputLocalPlayerSubsystem>(PC->GetLocalPlayer()))
		{
			if (CameraMappingContext)
			{
				InputSubsystem->AddMappingContext(CameraMappingContext, 0);
			}
		}

		if (!CameraMappingContext)
		{
			GLS_LOG(LogCNCamera, Warning, TEXT("[ACNCameraPawn] CameraMappingContext nullptr - 입력 바인딩 생략"));
		}
	}
}

void ACNCameraPawn::Tick(float DeltaTime)
{
	Super::Tick(DeltaTime);

	// 줌 보간
	SpringArm->TargetArmLength = FMath::FInterpTo(SpringArm->TargetArmLength, TargetArmLength, DeltaTime, ZoomInterpSpeed);

	// 스냅 회전 보간 (R/T 진행 중일 때만, 각도 래핑 안전)
	if (bIsSnapping)
	{
		FRotator Current = SpringArm->GetRelativeRotation();
		FRotator Target(Current.Pitch, SnapTargetYaw, Current.Roll);
		FRotator NewRot = FMath::RInterpTo(Current, Target, DeltaTime, RotateInterpSpeed);
		SpringArm->SetRelativeRotation(NewRot);

		// 목표에 도달하면 스냅 종료
		if (FMath::Abs(FRotator::NormalizeAxis(NewRot.Yaw - SnapTargetYaw)) < 0.5f)
		{
			NewRot.Yaw = SnapTargetYaw;
			SpringArm->SetRelativeRotation(NewRot);
			bIsSnapping = false;
		}
	}
}

void ACNCameraPawn::SetupPlayerInputComponent(UInputComponent* PlayerInputComponent)
{
	Super::SetupPlayerInputComponent(PlayerInputComponent);

	UEnhancedInputComponent* EIC = CastChecked<UEnhancedInputComponent>(PlayerInputComponent);

	if (CameraMoveAction)
	{
		EIC->BindAction(CameraMoveAction, ETriggerEvent::Triggered, this, &ACNCameraPawn::Input_CameraMove);
	}
	if (CameraZoomAction)
	{
		EIC->BindAction(CameraZoomAction, ETriggerEvent::Triggered, this, &ACNCameraPawn::Input_CameraZoom);
	}
	if (CameraLookAction)
	{
		EIC->BindAction(CameraLookAction, ETriggerEvent::Triggered, this, &ACNCameraPawn::Input_CameraLook);
	}
	if (CameraRotateAction)
	{
		EIC->BindAction(CameraRotateAction, ETriggerEvent::Started, this, &ACNCameraPawn::Input_CameraRotate);
	}
}

void ACNCameraPawn::Input_CameraMove(const FInputActionValue& Value)
{
	const FVector2D Axis = Value.Get<FVector2D>();
	if (Axis.IsNearlyZero())
	{
		return;
	}

	// SpringArm의 월드 Yaw 기준으로 이동 방향 계산
	const FRotator YawRotation(0.0f, SpringArm->GetComponentRotation().Yaw, 0.0f);
	const FRotationMatrix RotMatrix(YawRotation);
	const FVector Forward = RotMatrix.GetUnitAxis(EAxis::X);
	const FVector Right = RotMatrix.GetUnitAxis(EAxis::Y);

	AddMovementInput(Forward, Axis.Y);
	AddMovementInput(Right, Axis.X);
}

void ACNCameraPawn::Input_CameraZoom(const FInputActionValue& Value)
{
	const float Axis = Value.Get<float>();
	TargetArmLength = FMath::Clamp(TargetArmLength - Axis * ZoomStep, ZoomMin, ZoomMax);
	// Tick에서 보간 처리
}

void ACNCameraPawn::Input_CameraLook(const FInputActionValue& Value)
{
	const FVector2D Delta = Value.Get<FVector2D>();
	if (Delta.IsNearlyZero())
	{
		return;
	}

	// 스냅 진행 중이면 마우스 Look 무시 (스냅 완료 후 자유 회전 가능)
	if (bIsSnapping)
	{
		return;
	}

	// SpringArm 자유 회전 (Yaw + Pitch)
	FRotator Current = SpringArm->GetRelativeRotation();
	Current.Yaw += Delta.X * LookSensitivity;
	Current.Pitch = FMath::Clamp(Current.Pitch + Delta.Y * LookSensitivity, -89.0f, -10.0f);
	SpringArm->SetRelativeRotation(Current);
}

void ACNCameraPawn::Input_CameraRotate(const FInputActionValue& Value)
{
	const float Direction = Value.Get<float>();
	if (FMath::IsNearlyZero(Direction))
	{
		return;
	}

	// 현재 Yaw에서 가장 가까운 다음 90도 스냅 값 계산
	const float CurrentYaw = SpringArm->GetRelativeRotation().Yaw;

	if (Direction > 0.0f)
	{
		// T: 오른쪽 → 다음 90도 (올림)
		SnapTargetYaw = static_cast<float>(FMath::CeilToInt32(CurrentYaw / 90.0f + 0.01f)) * 90.0f;
	}
	else
	{
		// R: 왼쪽 → 이전 90도 (내림)
		SnapTargetYaw = static_cast<float>(FMath::FloorToInt32(CurrentYaw / 90.0f - 0.01f)) * 90.0f;
	}

	// -180~180 범위로 정규화 (UE 내부 Rotation 정규화와 일치)
	SnapTargetYaw = FRotator::NormalizeAxis(SnapTargetYaw);

	bIsSnapping = true;
}
