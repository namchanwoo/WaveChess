// Copyright CN Project. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Pawn.h"
#include "ACNCameraPawn.generated.h"

class UFloatingPawnMovement;
class USphereComponent;
class USpringArmComponent;
class UCameraComponent;
class UInputAction;
class UInputMappingContext;
struct FInputActionValue;

/**
 * 3D 탑다운 카메라 Pawn
 * DefaultPawn의 FloatingPawnMovement를 활용하되 EnhancedInput 사용
 */
UCLASS()
class CN_API ACNCameraPawn : public APawn
{
	GENERATED_BODY()

public:
	/** 기본 생성자 */
	ACNCameraPawn();

protected:
	/*--------------------------------------------
		Override Functions
	--------------------------------------------*/

	//~ Begin APawn Interface
	/** EnhancedInput 바인딩 */
	virtual void SetupPlayerInputComponent(UInputComponent* PlayerInputComponent) override;
	//~ End APawn Interface

	//~ Begin AActor Interface
	virtual void BeginPlay() override;
	virtual void Tick(float DeltaTime) override;
	//~ End AActor Interface

private:
	/*--------------------------------------------
		Internal Logic
	--------------------------------------------*/

	/** WASD 팬 이동 */
	void Input_CameraMove(const FInputActionValue& Value);

	/** 마우스 휠 줌 */
	void Input_CameraZoom(const FInputActionValue& Value);

	/** 마우스 X/Y 자유 회전 (Look) */
	void Input_CameraLook(const FInputActionValue& Value);

	/** R/T 90도 스냅 회전 */
	void Input_CameraRotate(const FInputActionValue& Value);

protected:
	/*--------------------------------------------
		Configuration - Input
	--------------------------------------------*/

	/** 입력 매핑 컨텍스트 */
	UPROPERTY(EditDefaultsOnly, Category = "CN|Input")
	TObjectPtr<UInputMappingContext> CameraMappingContext;

	/** 이동 액션 (Axis2D: WASD) */
	UPROPERTY(EditDefaultsOnly, Category = "CN|Input")
	TObjectPtr<UInputAction> CameraMoveAction;

	/** 줌 액션 (Axis1D: 마우스 휠) */
	UPROPERTY(EditDefaultsOnly, Category = "CN|Input")
	TObjectPtr<UInputAction> CameraZoomAction;

	/** 마우스 Look 액션 (Axis2D: 마우스 델타) */
	UPROPERTY(EditDefaultsOnly, Category = "CN|Input")
	TObjectPtr<UInputAction> CameraLookAction;

	/** 90도 스냅 회전 액션 (Axis1D: R=-1, T=+1) */
	UPROPERTY(EditDefaultsOnly, Category = "CN|Input")
	TObjectPtr<UInputAction> CameraRotateAction;

	/*--------------------------------------------
		Configuration - Camera
	--------------------------------------------*/

	/** WASD 이동 최대 속도 (cm/s) */
	UPROPERTY(EditAnywhere, Category = "CN|Config")
	float CameraMoveSpeed = 1200.0f;

	/** 줌 단계당 변화량 (휠 1틱당 변화 거리) */
	UPROPERTY(EditAnywhere, Category = "CN|Config")
	float ZoomStep = 300.0f;

	/** 시작 줌 거리 (SpringArm 초기 길이) */
	UPROPERTY(EditAnywhere, Category = "CN|Config")
	float ZoomDefault = 1000.0f;

	/** 최소 줌 거리 (SpringArm 길이) */
	UPROPERTY(EditAnywhere, Category = "CN|Config")
	float ZoomMin = 300.0f;

	/** 최대 줌 거리 */
	UPROPERTY(EditAnywhere, Category = "CN|Config")
	float ZoomMax = 2000.0f;

	/** 줌 보간 속도 */
	UPROPERTY(EditAnywhere, Category = "CN|Config")
	float ZoomInterpSpeed = 10.0f;

	/** 회전 감도 */
	UPROPERTY(EditAnywhere, Category = "CN|Config")
	float LookSensitivity = 1.0f;

	/** 90도 스냅 회전 보간 속도 */
	UPROPERTY(EditAnywhere, Category = "CN|Config")
	float RotateInterpSpeed = 8.0f;

private:
	/*--------------------------------------------
		Cached References
	--------------------------------------------*/

	/** 충돌 구체 (루트) */
	UPROPERTY(VisibleAnywhere, Category = "CN|Debug")
	TObjectPtr<USphereComponent> CollisionComp;

	/** 자유 비행 이동 컴포넌트 */
	UPROPERTY(VisibleAnywhere, Category = "CN|Debug")
	TObjectPtr<UFloatingPawnMovement> MovementComp;

	/** 스프링 암 */
	UPROPERTY(VisibleAnywhere, Category = "CN|Debug")
	TObjectPtr<USpringArmComponent> SpringArm;

	/** 카메라 */
	UPROPERTY(VisibleAnywhere, Category = "CN|Debug")
	TObjectPtr<UCameraComponent> Camera;

	/*--------------------------------------------
		Runtime State
	--------------------------------------------*/

	/** 줌 목표 거리 */
	float TargetArmLength;

	/** 스냅 회전 목표 Yaw (R/T 전용) */
	float SnapTargetYaw;

	/** 스냅 회전 진행 중 여부 */
	bool bIsSnapping = false;
};