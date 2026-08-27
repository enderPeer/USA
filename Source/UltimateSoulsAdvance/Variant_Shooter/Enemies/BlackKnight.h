// Copyright Epic Games, Inc. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "UltimateSoulsAdvanceCharacter.h"
#include "BlackKnight.generated.h"

class UStaticMeshComponent;
class UPointLightComponent;
class UMaterialInterface;
class UAnimSequenceBase;
class UDamageType;

DECLARE_DYNAMIC_MULTICAST_DELEGATE(FKnightDeathDelegate);

/** Behavior states for the Black Knight */
enum class EKnightState : uint8
{
	Idle,
	Chase,
	Telegraph,
	Strike
};

/**
 *  A sword-wielding melee enemy.
 *  Chases the player in a straight line, telegraphs its attacks with a wind-up,
 *  then delivers a melee strike. Ragdolls on death.
 */
UCLASS()
class ULTIMATESOULSADVANCE_API ABlackKnight : public AUltimateSoulsAdvanceCharacter
{
	GENERATED_BODY()

	/** Sword mesh held in the right hand */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Components", meta = (AllowPrivateAccess = "true"))
	UStaticMeshComponent* SwordMesh;

	/** Warning light shown while an attack is being telegraphed */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Components", meta = (AllowPrivateAccess = "true"))
	UPointLightComponent* TelegraphLight;

public:

	/** Current HP for this character. It dies if it reaches zero through damage */
	UPROPERTY(VisibleInstanceOnly, Transient, Category="Combat")
	float CurrentHP = 0.0f;

protected:

	/** Material applied to the mannequin and sword meshes */
	UPROPERTY(EditDefaultsOnly, Category="Appearance")
	UMaterialInterface* KnightMaterial;

	/** HP this character starts with */
	UPROPERTY(EditAnywhere, Category="Combat", meta = (ClampMin = 1))
	float MaxHP = 120.0f;

	/** Distance at which this character notices and chases the player */
	UPROPERTY(EditAnywhere, Category="Combat", meta = (ClampMin = 0))
	float AggroRadius = 2800.0f;

	/** Distance at which this character stops chasing and attacks */
	UPROPERTY(EditAnywhere, Category="Combat", meta = (ClampMin = 0))
	float AttackRange = 220.0f;

	/** Maximum height difference at which a melee strike can connect */
	UPROPERTY(EditAnywhere, Category="Combat", meta = (ClampMin = 0))
	float MeleeHeightTolerance = 200.0f;

	/** Damage dealt by each melee strike */
	UPROPERTY(EditAnywhere, Category="Combat", meta = (ClampMin = 0))
	float MeleeDamage = 25.0f;

	/** Duration of the attack wind-up */
	UPROPERTY(EditAnywhere, Category="Combat", meta = (ClampMin = 0.1, Units = "s"))
	float TelegraphTime = 0.9f;

	/** Time into the strike at which damage is applied */
	UPROPERTY(EditAnywhere, Category="Combat", meta = (ClampMin = 0, Units = "s"))
	float StrikeDamageDelay = 0.25f;

	/** Time to recover after a strike before resuming the chase */
	UPROPERTY(EditAnywhere, Category="Combat", meta = (ClampMin = 0.1, Units = "s"))
	float StrikeRecoverTime = 1.1f;

	/** Time between chase move request updates */
	UPROPERTY(EditAnywhere, Category="Combat", meta = (ClampMin = 0.1, Units = "s"))
	float RepathInterval = 0.5f;

	/** Type of damage dealt by melee strikes */
	UPROPERTY(EditAnywhere, Category="Combat")
	TSubclassOf<UDamageType> MeleeDamageType;

	/** Walk speed while chasing the player */
	UPROPERTY(EditAnywhere, Category="Movement", meta = (ClampMin = 0))
	float ChaseSpeed = 420.0f;

	/** Wind-up animation played while telegraphing an attack */
	UPROPERTY(EditDefaultsOnly, Category="Animation")
	UAnimSequenceBase* TelegraphAnim;

	/** Swing animation played during the strike */
	UPROPERTY(EditDefaultsOnly, Category="Animation")
	UAnimSequenceBase* StrikeAnim;

	/** Name of the anim slot attack animations play through */
	UPROPERTY(EditAnywhere, Category="Animation")
	FName AttackAnimSlot = FName("DefaultSlot");

	/** Name of the collision profile to use during ragdoll death */
	UPROPERTY(EditAnywhere, Category="Damage")
	FName RagdollCollisionProfile = FName("Ragdoll");

	/** Time to wait after death before destroying this actor */
	UPROPERTY(EditAnywhere, Category="Damage")
	float DeferredDestructionTime = 5.0f;

	/** Team byte for this character */
	UPROPERTY(EditAnywhere, Category="Team")
	uint8 TeamByte = 1;

	/** Actor tag to grant this character when it dies */
	UPROPERTY(EditAnywhere, Category="Team")
	FName DeathTag = FName("Dead");

	/** Actor tag that marks a potential target as dead */
	UPROPERTY(EditAnywhere, Category="Combat")
	FName TargetDeadTag = FName("Dead");

	/** Current behavior state */
	EKnightState CurrentState = EKnightState::Idle;

	/** World location this character spawned at. Targets beyond AggroRadius of it are ignored, and it walks back when there is no target */
	FVector HomeLocation = FVector::ZeroVector;

	/** Time elapsed since the last chase move request */
	float TimeSinceRepath = 0.0f;

	/** If true, this character has already died */
	bool bIsDead = false;

	/** Wind-up completion timer */
	FTimerHandle TelegraphTimer;

	/** Strike damage application timer */
	FTimerHandle StrikeTimer;

	/** Strike recovery timer */
	FTimerHandle RecoverTimer;

	/** Deferred destruction on death timer */
	FTimerHandle DeathTimer;

public:

	/** Delegate called when this knight dies */
	FKnightDeathDelegate OnKnightDeath;

public:

	/** Constructor */
	ABlackKnight();

protected:

	/** Gameplay initialization */
	virtual void BeginPlay() override;

	/** Gameplay cleanup */
	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;

public:

	/** Per-frame behavior update */
	virtual void Tick(float DeltaSeconds) override;

	/** Handle incoming damage */
	virtual float TakeDamage(float Damage, struct FDamageEvent const& DamageEvent, AController* EventInstigator, AActor* DamageCauser) override;

	/** Returns true if this knight has died */
	bool IsDead() const { return bIsDead; }

protected:

	/** Returns the player pawn if it is a valid chase target, or nullptr otherwise */
	APawn* AcquireTarget() const;

	/** Issues a chase move request toward the target */
	void IssueChase(APawn* Target);

	/** Issues a move request back toward the home location */
	void IssueReturnHome();

	/** Halts the chase and starts the attack wind-up */
	void BeginTelegraph();

	/** Swings the sword once the wind-up completes */
	void BeginStrike();

	/** Applies melee damage if the target is still within reach */
	void ApplyStrikeDamage();

	/** Ends the strike recovery and resumes the chase */
	void FinishStrike();

	/** Plays an animation on the mesh, scaled to last Duration seconds */
	void PlayAttackAnimation(UAnimSequenceBase* Anim, float Duration);

	/** Called when HP is depleted and the character should die */
	void Die();

	/** Called after death to destroy the actor */
	void DeferredDestruction();
};
