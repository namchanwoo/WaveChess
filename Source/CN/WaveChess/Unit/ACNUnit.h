// Copyright CN Project. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Pawn.h"
#include "AbilitySystemInterface.h"
#include "GameplayTagContainer.h"
#include "WaveChess/GAS/UCNAbilitySet.h"
#include "WaveChess/GAS/CNSoulRewardTypes.h"
#include "ACNUnit.generated.h"

class UCapsuleComponent;
class UDecalComponent;
class USceneComponent;
class USkeletalMeshComponent;
class UStaticMeshComponent;
class UWidgetComponent;
class UCNAbilitySystemComponent;
class UCNUnitAttributeSet;
class UCNUnitDefinition;
class UCNUW_UnitStatus;

DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FCNOnUnitDeath, ACNUnit*, DeadUnit);
DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FCNOnSlingshotStopped, ACNUnit*, Unit);
DECLARE_DYNAMIC_MULTICAST_DELEGATE_TwoParams(FCNOnSoulCountChanged, ACNUnit*, Unit, int32, NewCount);
DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FCNOnSoulRewardReady, ACNUnit*, Unit);

/**
 * 아레나 유닛 Pawn (v3.0)
 * ASC를 직접 소유하고, GameplayTag로 진영(Ally/Enemy) 구분
 * CapsuleBody(UCapsuleComponent)가 루트 — Chaos Physics 기반 슬링샷 지원
 * 캡슐 크기는 BP에서 설정, 물리 속성은 UnitDef 데이터 에셋에서 로드
 */
UCLASS(BlueprintType, Blueprintable)
class CN_API ACNUnit : public APawn, public IAbilitySystemInterface
{
	GENERATED_BODY()

public:
	/** 기본 생성자 */
	ACNUnit();

	/*--------------------------------------------
		Override Functions
	--------------------------------------------*/

	//~ Begin AActor Interface
	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;
	//~ End AActor Interface

	//~ Begin IAbilitySystemInterface
	/** ASC 반환 */
	virtual UAbilitySystemComponent* GetAbilitySystemComponent() const override;
	//~ End IAbilitySystemInterface

	/*--------------------------------------------
		Public API - Initialization
	--------------------------------------------*/

	/**
	 * GAS 초기화 + 물리 속성 적용 — 스폰 후 외부에서 호출
	 * AbilitySet 부여, 태그 설정, UnitDef 물리 속성 적용, 충돌 이벤트 구독
	 */
	UFUNCTION(BlueprintCallable, Category = "CN|Unit")
	void InitializeAbilities(FGameplayTag FactionTag);

	/*--------------------------------------------
		Public API - Placement
	--------------------------------------------*/

	/** 월드 위치에 배치 (물리 비활성 상태) */
	UFUNCTION(BlueprintCallable, Category = "CN|Unit")
	void PlaceAtPosition(FVector WorldPosition);

	/** 아레나에서 제거 (숨김 + 충돌 비활성) */
	UFUNCTION(BlueprintCallable, Category = "CN|Unit")
	void RemoveFromArena();

	/*--------------------------------------------
		Public API - Slingshot
	--------------------------------------------*/

	/** 슬링샷 발사 — 물리 시뮬레이션 활성화 + Impulse 적용 */
	UFUNCTION(BlueprintCallable, Category = "CN|Unit")
	void LaunchSlingshot(FVector Direction, float Power);

	/** 슬라이딩 중 여부 (물리 시뮬레이션 활성 상태) */
	UFUNCTION(BlueprintCallable, Category = "CN|Unit")
	bool IsSliding() const;

	/** 캡슐 바디 접근 */
	FORCEINLINE UCapsuleComponent* GetCapsuleBody() const { return CapsuleBody; }

	/** 캡슐 반지름 반환 (궤적 미리보기 등에서 사용) */
	UFUNCTION(BlueprintCallable, Category = "CN|Unit")
	float GetCollisionRadius() const;

	/** 비주얼을 해당 방향으로 즉시 회전 (드래그 시 방향 미리보기용) */
	UFUNCTION(BlueprintCallable, Category = "CN|Unit")
	void SetFacingDirection(const FVector& Direction);

	/*--------------------------------------------
		Public API - Slingshot Visual
	--------------------------------------------*/

	/** 슬링샷 에이밍 비주얼 활성화 (오버레이 + 데칼 + 밴드) */
	void ShowSlingshotAiming();

	/** 슬링샷 에이밍 비주얼 비활성화 */
	void HideSlingshotAiming();

	/** 슬링샷 데칼 업데이트 (발사 방향에 맞춰 회전) */
	void UpdateSlingshotDecal(const FVector& LaunchDir);

	/** 슬링샷 밴드 업데이트 (마우스 월드 위치까지 스트레칭) */
	void UpdateSlingshotBand(const FVector& MouseWorldPos);

	/*--------------------------------------------
		Public API - Combat Query
	--------------------------------------------*/

	/** 사망 여부 (Dead 태그 확인) */
	UFUNCTION(BlueprintCallable, Category = "CN|Unit")
	bool IsDead() const;

	/** 아군 여부 */
	UFUNCTION(BlueprintCallable, Category = "CN|Unit")
	bool IsAlly() const;

	/** 적군 여부 */
	UFUNCTION(BlueprintCallable, Category = "CN|Unit")
	bool IsEnemy() const;

	/*--------------------------------------------
		Public API - Soul Reward
	--------------------------------------------*/

	/** 소울 흡수 — 카운터 증가, 10개 도달 시 OnSoulRewardReady 브로드캐스트 */
	UFUNCTION(BlueprintCallable, Category = "CN|Unit")
	void AddSoulCount(int32 Amount = 1);

	/** 현재 소울 카운트 */
	UFUNCTION(BlueprintCallable, Category = "CN|Unit")
	int32 GetSoulCount() const { return SoulCount; }

	/** 선택된 보상 적용 — GA 부여 + 즉시 보상 트리거 */
	UFUNCTION(BlueprintCallable, Category = "CN|Unit")
	void ApplySoulReward(const FCNSoulReward& SelectedReward);

	/** 부여된 보상 목록 (카드 컨테이너 UI 표시용) */
	UFUNCTION(BlueprintCallable, Category = "CN|Unit")
	const TArray<FCNSoulRewardGrantedHandle>& GetGrantedRewards() const { return GrantedRewards; }

	UFUNCTION(BlueprintCallable, Category = "CN|Unit")
	int32 GetSoulRewardThreshold(){return SoulRewardThreshold;}
	
	/*--------------------------------------------
		Public API - Getter
	--------------------------------------------*/

	/** 유닛 정의 에셋 */
	FORCEINLINE const UCNUnitDefinition* GetUnitDefinition() const { return UnitDef; }

	/** AttributeSet 접근 */
	UFUNCTION(BlueprintCallable, Category = "CN|Unit")
	const UCNUnitAttributeSet* GetAttributeSet() const;

private:
	/*--------------------------------------------
		Internal Logic
	--------------------------------------------*/

	/** 사망 처리 — Dead 태그 감지 시 호출 */
	void OnDeadTagChanged(const FGameplayTag CallbackTag, int32 NewCount);

	/** UnitDef의 PhysicsConfig를 CapsuleBody에 적용 */
	void ApplyPhysicsConfig();

	/** 상태 위젯 초기화 (InitializeAbilities 이후 호출) */
	void SetupStatusWidget();

	/** 슬링샷 정지 감지 (타이머 콜백) + 이동 방향으로 비주얼 회전 */
	void CheckSlingshotStop();

	/*--------------------------------------------
		Internal Logic - Collision
	--------------------------------------------*/

	/** 물리 충돌 콜백 — 유닛-유닛 데미지 */
	UFUNCTION()
	void OnUnitPhysicsHit(UPrimitiveComponent* HitComp, AActor* OtherActor,
	                      UPrimitiveComponent* OtherComp, FVector NormalImpulse, const FHitResult& Hit);

	/** 충돌 쿨다운 체크 (동일 액터 재충돌 무시) */
	bool IsCollisionOnCooldown(AActor* OtherActor) const;

	/** 충돌 쿨다운 등록 */
	void RegisterCollisionCooldown(AActor* OtherActor);

	/** 대상 유닛에게 직접 데미지 GE 적용 (GA 컨텍스트 불필요) */
	void ApplyCollisionDamage(ACNUnit* Target, float DamageAmount);

protected:
	/*--------------------------------------------
		Configuration
	--------------------------------------------*/

	/** 유닛 정의 에셋 (BP에서 할당) */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "CN|Config")
	TObjectPtr<UCNUnitDefinition> UnitDef;

	/** 소울 보상 트리거 임계치 (테스트용 조절 가능) */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "CN|Config")
	int32 SoulRewardThreshold = 5;

	/*--------------------------------------------
		Configuration - Slingshot Visual
	--------------------------------------------*/

	/** 슬링샷 오라 머티리얼 (SkeletalMesh 오버레이) */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "CN|Config|SlingshotVisual")
	TObjectPtr<UMaterialInterface> SlingshotAuraMaterial;

	/** 슬링샷 파워 서클 데칼 머티리얼 */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "CN|Config|SlingshotVisual")
	TObjectPtr<UMaterialInterface> SlingshotDecalMaterial;

	/** 슬링샷 밴드 머티리얼 */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "CN|Config|SlingshotVisual")
	TObjectPtr<UMaterialInterface> SlingshotBandMaterial;

private:
	/*--------------------------------------------
		Components
	--------------------------------------------*/

	/** 캡슐 바디 (루트) — Chaos Physics 충돌/시뮬레이션, 크기는 BP에서 설정 */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "CN|Visual", meta = (AllowPrivateAccess = "true"))
	TObjectPtr<UCapsuleComponent> CapsuleBody;

	/** 비주얼 루트 (BP 호환용, CapsuleBody의 자식) */
	UPROPERTY(VisibleAnywhere, Category = "CN|Debug")
	TObjectPtr<USceneComponent> SceneRoot;

	/** 스켈레탈 메시 */
	UPROPERTY(VisibleAnywhere,BlueprintReadOnly, Category = "CN|Visual", meta = (AllowPrivateAccess = "true"))
	TObjectPtr<USkeletalMeshComponent> SkeletalMeshComp;

	/** 유닛 상태 위젯 컴포넌트 */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "CN|Visual", meta = (AllowPrivateAccess = "true"))
	TObjectPtr<UWidgetComponent> StatusWidgetComp;

	/** 어빌리티 시스템 컴포넌트 */
	UPROPERTY(VisibleAnywhere, Category = "CN|Debug")
	TObjectPtr<UCNAbilitySystemComponent> AbilitySystemComp;

	/** 슬링샷 파워 서클 데칼 */
	UPROPERTY(VisibleAnywhere, Category = "CN|Visual")
	TObjectPtr<UDecalComponent> SlingshotDecalComp;

	/** 슬링샷 에너지 밴드 메시 */
	UPROPERTY(VisibleAnywhere, Category = "CN|Visual")
	TObjectPtr<UStaticMeshComponent> SlingshotBandComp;

	/*--------------------------------------------
		Runtime State
	--------------------------------------------*/

	/** AbilitySet 부여 핸들 (해제용) */
	FCNAbilitySet_GrantedHandles GrantedHandles;

	/** GAS 초기화 완료 여부 */
	bool bAbilitiesInitialized = false;

	/** 슬라이딩 중 여부 (물리 시뮬레이션 활성) */
	UPROPERTY(VisibleAnywhere, Category = "CN|Debug")
	bool bIsSliding = false;

	/** 슬링샷 정지 감지 타이머 핸들 */
	FTimerHandle SlingshotStopTimerHandle;

	/** 충돌 쿨다운 맵 (액터 → 마지막 충돌 시간) */
	TMap<TWeakObjectPtr<AActor>, double> CollisionCooldownMap;

	/** 현재 소울 카운트 (0~9, 10 도달 시 보상 트리거 후 차감) */
	int32 SoulCount = 0;

	/** 부여된 보상 핸들 목록 (해제 + UI 표시용) */
	UPROPERTY()
	TArray<FCNSoulRewardGrantedHandle> GrantedRewards;

public:
	/*--------------------------------------------
		Delegates
	--------------------------------------------*/

	/** 유닛 사망 시 브로드캐스트 */
	UPROPERTY(BlueprintAssignable, Category = "CN|Events")
	FCNOnUnitDeath OnUnitDeath;

	/** 슬링샷 정지 시 브로드캐스트 */
	UPROPERTY(BlueprintAssignable, Category = "CN|Events")
	FCNOnSlingshotStopped OnSlingshotStopped;

	/** 소울 카운트 변경 시 브로드캐스트 (UI 소울바 바인딩) */
	UPROPERTY(BlueprintAssignable, Category = "CN|Events")
	FCNOnSoulCountChanged OnSoulCountChanged;

	/** 소울 보상 선택 준비 (10개 도달, 카드 선택 트리거) */
	UPROPERTY(BlueprintAssignable, Category = "CN|Events")
	FCNOnSoulRewardReady OnSoulRewardReady;
};