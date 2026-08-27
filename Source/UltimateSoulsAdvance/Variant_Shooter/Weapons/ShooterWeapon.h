// Copyright Epic Games, Inc. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "ShooterWeaponHolder.h"
#include "Animation/AnimInstance.h"
#include "ShooterWeapon.generated.h"

class IShooterWeaponHolder;
class AShooterProjectile;
class USkeletalMeshComponent;
class UAnimMontage;
class UAnimInstance;
class UAnimSequenceBase;
class USoundBase;
class UPointLightComponent;
class UCameraShakeBase;

/**
 *  Base class for a simple first person shooter weapon
 *  Provides both first person and third person perspective meshes
 *  Handles ammo and firing logic
 *  Interacts with the weapon owner through the ShooterWeaponHolder interface
 */
UCLASS(abstract)
class ULTIMATESOULSADVANCE_API AShooterWeapon : public AActor
{
	GENERATED_BODY()
	
	/** First person perspective mesh */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Components", meta = (AllowPrivateAccess = "true"))
	USkeletalMeshComponent* FirstPersonMesh;

	/** Third person perspective mesh */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Components", meta = (AllowPrivateAccess = "true"))
	USkeletalMeshComponent* ThirdPersonMesh;

	/** Short-lived light flash at the muzzle when firing */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Components", meta = (AllowPrivateAccess = "true"))
	UPointLightComponent* MuzzleFlashLight;

protected:

	/** Cast pointer to the weapon owner */
	IShooterWeaponHolder* WeaponOwner;

	/** Type of projectiles this weapon will shoot */
	UPROPERTY(EditAnywhere, Category="Ammo")
	TSubclassOf<AShooterProjectile> ProjectileClass;

	/** Number of bullets in a magazine */
	UPROPERTY(EditAnywhere, Category="Ammo", meta = (ClampMin = 1, ClampMax = 100))
	int32 MagazineSize = 10;

	/** Number of bullets in the current magazine */
	UPROPERTY(VisibleInstanceOnly, Transient, Category="Ammo")
	int32 CurrentBullets = 0;

	/** Time it takes to reload when the magazine empties */
	UPROPERTY(EditAnywhere, Category="Ammo", meta = (ClampMin = 0.1, ClampMax = 10, Units = "s"))
	float ReloadTime = 2.2f;

	/** Mana consumed from the owner to start a reload */
	UPROPERTY(EditAnywhere, Category="Ammo", meta = (ClampMin = 0))
	float ReloadManaCost = 20.0f;

	/** True while the weapon is reloading; firing is blocked */
	UPROPERTY(VisibleInstanceOnly, Transient, Category="Ammo")
	bool bIsReloading = false;

	/** Timer for finishing a reload */
	FTimerHandle ReloadTimer;

	/** Animation to play on the owner's first person arms while reloading.
	 *  A montage plays directly; a plain sequence plays as a dynamic slot montage.
	 *  When unset, the weapon does a procedural reload dip instead. */
	UPROPERTY(EditAnywhere, Category="Animation")
	UAnimSequenceBase* ReloadAnim;

	/** If true, the weapon is animating a procedural reload dip (no ReloadAnim set) */
	bool bProceduralReloadDip = false;

	/** Seconds elapsed in the current procedural reload dip */
	float ReloadDipElapsed = 0.0f;

	/** First person mesh relative rotation to restore after the procedural dip */
	FRotator BaseFirstPersonMeshRotation = FRotator::ZeroRotator;

	/** Sound played at the muzzle for each shot */
	UPROPERTY(EditAnywhere, Category="Feedback")
	USoundBase* FiringSound;

	/** Camera shake applied to player owners for each shot */
	UPROPERTY(EditAnywhere, Category="Feedback")
	TSubclassOf<UCameraShakeBase> FiringCameraShake;

	/** Peak intensity of the muzzle flash light */
	UPROPERTY(EditAnywhere, Category="Feedback", meta = (ClampMin = 0))
	float MuzzleFlashIntensity = 5000.0f;

	/** How long the muzzle flash light stays on per shot */
	UPROPERTY(EditAnywhere, Category="Feedback", meta = (ClampMin = 0.01, ClampMax = 0.5, Units = "s"))
	float MuzzleFlashDuration = 0.05f;

	/** Timer for turning off the muzzle flash light */
	FTimerHandle MuzzleFlashTimer;

	/** Animation montage to play when firing this weapon */
	UPROPERTY(EditAnywhere, Category="Animation")
	UAnimMontage* FiringMontage;

	/** AnimInstance class to set for the first person character mesh when this weapon is active */
	UPROPERTY(EditAnywhere, Category="Animation")
	TSubclassOf<UAnimInstance> FirstPersonAnimInstanceClass;

	/** AnimInstance class to set for the third person character mesh when this weapon is active */
	UPROPERTY(EditAnywhere, Category="Animation")
	TSubclassOf<UAnimInstance> ThirdPersonAnimInstanceClass;

	/** Cone half-angle for variance while aiming */
	UPROPERTY(EditAnywhere, Category="Aim", meta = (ClampMin = 0, ClampMax = 90, Units = "Degrees"))
	float AimVariance = 0.0f;

	/** Amount of firing recoil to apply to the owner */
	UPROPERTY(EditAnywhere, Category="Aim", meta = (ClampMin = 0, ClampMax = 100))
	float FiringRecoil = 0.0f;

	/** Name of the first person muzzle socket where projectiles will spawn */
	UPROPERTY(EditAnywhere, Category="Aim")
	FName MuzzleSocketName;

	/** Distance ahead of the muzzle that bullets will spawn at */
	UPROPERTY(EditAnywhere, Category="Aim", meta = (ClampMin = 0, ClampMax = 1000, Units = "cm"))
	float MuzzleOffset = 10.0f;

	/** If true, this weapon will automatically fire at the refire rate */
	UPROPERTY(EditAnywhere, Category="Refire")
	bool bFullAuto = false;

	/** Time between shots for this weapon. Affects both full auto and semi auto modes */
	UPROPERTY(EditAnywhere, Category="Refire", meta = (ClampMin = 0, ClampMax = 5, Units = "s"))
	float RefireRate = 0.5f;

	/** Game time of last shot fired, used to enforce refire rate on semi auto */
	float TimeOfLastShot = 0.0f;

	/** If true, the weapon is currently firing */
	bool bIsFiring = false;

	/** Timer to handle full auto refiring */
	FTimerHandle RefireTimer;

	/** Cast pawn pointer to the owner for AI perception system interactions */
	TObjectPtr<APawn> PawnOwner;

	/** Loudness of the shot for AI perception system interactions */
	UPROPERTY(EditAnywhere, Category="Perception", meta = (ClampMin = 0, ClampMax = 100))
	float ShotLoudness = 1.0f;

	/** Max range of shot AI perception noise */
	UPROPERTY(EditAnywhere, Category="Perception", meta = (ClampMin = 0, ClampMax = 100000, Units = "cm"))
	float ShotNoiseRange = 300.0f;

	/** Tag to apply to noise generated by shooting this weapon */
	UPROPERTY(EditAnywhere, Category="Perception")
	FName NoiseOwnerTag = FName("Shot");

public:	

	/** Constructor */
	AShooterWeapon();

protected:

	/** Gameplay initialization */
	virtual void BeginPlay() override;

	/** Gameplay Cleanup */
	virtual void EndPlay(EEndPlayReason::Type EndPlayReason) override;

	/** Drives the procedural reload dip */
	virtual void Tick(float DeltaSeconds) override;

protected:

	/** Called when the weapon's owner is destroyed */
	UFUNCTION()
	void OnOwnerDestroyed(AActor* DestroyedActor);

public:

	/** Activates this weapon and gets it ready to fire */
	void ActivateWeapon(const FName& OwnerTag);

	/** Deactivates this weapon */
	void DeactivateWeapon();

	/** Start firing this weapon */
	void StartFiring();

	/** Stop firing this weapon */
	void StopFiring();

protected:

	/** Fire the weapon */
	virtual void Fire();

	/** Called when the refire rate time has passed while shooting semi auto weapons */
	void FireCooldownExpired();

	/** Fire a projectile towards the target location */
	virtual void FireProjectile(const FVector& TargetLocation);

	/** Begins reloading: blocks firing, plays the reload animation, schedules the refill */
	void StartReload();

	/** Called when the reload timer expires: refills the magazine and resumes fire if held */
	void FinishReload();

	/** Plays per-shot feedback: sound, muzzle flash light, camera shake */
	void PlayFireFeedback(const FVector& MuzzleLocation);

	/** Turns the muzzle flash light off again */
	void MuzzleFlashExpired();

	/** Calculates the spawn transform for projectiles shot by this weapon */
	FTransform CalculateProjectileSpawnTransform(const FVector& TargetLocation) const;

public:

	/** Returns the first person mesh */
	UFUNCTION(BlueprintPure, Category="Weapon")
	USkeletalMeshComponent* GetFirstPersonMesh() const { return FirstPersonMesh; };

	/** Returns the third person mesh */
	UFUNCTION(BlueprintPure, Category="Weapon")
	USkeletalMeshComponent* GetThirdPersonMesh() const { return ThirdPersonMesh; };

	/** Returns the first person anim instance class */
	const TSubclassOf<UAnimInstance>& GetFirstPersonAnimInstanceClass() const;

	/** Returns the third person anim instance class */
	const TSubclassOf<UAnimInstance>& GetThirdPersonAnimInstanceClass() const;

	/** Returns the magazine size */
	int32 GetMagazineSize() const { return MagazineSize; };

	/** Returns the current bullet count */
	int32 GetBulletCount() const { return CurrentBullets; }

	/** Returns true while the weapon is reloading */
	bool IsReloading() const { return bIsReloading; }

	/** Returns true while the weapon's trigger is held */
	bool IsFiring() const { return bIsFiring; }
};
