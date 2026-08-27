// Copyright Epic Games, Inc. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "UltimateSoulsAdvanceCharacter.h"
#include "ShooterWeaponHolder.h"
#include "ShooterCharacter.generated.h"

class AShooterSkill;
class AShooterWeapon;
class UInputAction;
class UInputComponent;
class UPawnNoiseEmitterComponent;

DECLARE_DYNAMIC_MULTICAST_DELEGATE_TwoParams(FBulletCountUpdatedDelegate, int32, MagazineSize, int32, Bullets);
DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FDamagedDelegate, float, LifePercent);

/**
 *  A player controllable first person shooter character
 *  Manages a weapon inventory through the IShooterWeaponHolder interface
 *  Manages health and death
 */
UCLASS(abstract)
class ULTIMATESOULSADVANCE_API AShooterCharacter : public AUltimateSoulsAdvanceCharacter, public IShooterWeaponHolder
{
	GENERATED_BODY()
	
	/** AI Noise emitter component */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Components", meta = (AllowPrivateAccess = "true"))
	UPawnNoiseEmitterComponent* PawnNoiseEmitter;

protected:

	/** Fire weapon input action */
	UPROPERTY(EditAnywhere, Category ="Input")
	UInputAction* FireAction;

	/** Switch weapon input action */
	UPROPERTY(EditAnywhere, Category ="Input")
	UInputAction* SwitchWeaponAction;

	/** Aim down sights input action */
	UPROPERTY(EditAnywhere, Category ="Input")
	UInputAction* AimAction;

	/** Input actions that trigger each skill slot */
	UPROPERTY(EditAnywhere, Category ="Input")
	TArray<UInputAction*> SkillActions;

	/** Name of the first person mesh weapon socket */
	UPROPERTY(EditAnywhere, Category ="Weapons")
	FName FirstPersonWeaponSocket = FName("HandGrip_R");

	/** Name of the third person mesh weapon socket */
	UPROPERTY(EditAnywhere, Category ="Weapons")
	FName ThirdPersonWeaponSocket = FName("HandGrip_R");

	/** Max distance to use for aim traces */
	UPROPERTY(EditAnywhere, Category ="Aim", meta = (ClampMin = 0, ClampMax = 100000, Units = "cm"))
	float MaxAimDistance = 10000.0f;

	/** Camera field of view while aiming down sights */
	UPROPERTY(EditAnywhere, Category ="Aim", meta = (ClampMin = 5, ClampMax = 170, Units = "deg"))
	float AimFOV = 55.0f;

	/** First person mesh field of view while aiming down sights */
	UPROPERTY(EditAnywhere, Category ="Aim", meta = (ClampMin = 5, ClampMax = 170, Units = "deg"))
	float AimFirstPersonFOV = 50.0f;

	/** Interpolation speed for the aim zoom in and out */
	UPROPERTY(EditAnywhere, Category ="Aim", meta = (ClampMin = 0.1, ClampMax = 50))
	float AimInterpSpeed = 12.0f;

	/** Look sensitivity scale applied while aiming down sights */
	UPROPERTY(EditAnywhere, Category ="Aim", meta = (ClampMin = 0.05, ClampMax = 1))
	float AimLookScale = 0.55f;

	/** Weapon spread scale applied while aiming down sights */
	UPROPERTY(EditAnywhere, Category ="Aim", meta = (ClampMin = 0, ClampMax = 1))
	float AimSpreadScale = 0.2f;

	/** Random horizontal kick per shot, as a fraction of the weapon's recoil. Zero disables the jitter */
	UPROPERTY(EditAnywhere, Category ="Aim", meta = (ClampMin = 0, ClampMax = 1))
	float RecoilYawJitterScale = 0.3f;

	/** True while the character is aiming down sights */
	UPROPERTY(VisibleInstanceOnly, Transient, Category ="Aim")
	bool bIsAiming = false;

	/** Camera field of view to return to when not aiming */
	float DefaultFOV = 90.0f;

	/** First person mesh field of view to return to when not aiming */
	float DefaultFirstPersonFOV = 70.0f;

	/** Montage slot used when playing reload animations as dynamic montages.
	 *  ABP_FP_Weapon routes montages through its "Arms" slot. */
	UPROPERTY(EditAnywhere, Category ="Animation")
	FName ReloadAnimSlot = FName("Arms");

	/** Max HP this character can have */
	UPROPERTY(EditAnywhere, Category="Health")
	float MaxHP = 100.0f;

	/** Current HP remaining to this character */
	float CurrentHP = 0.0f;

	/** Max mana this character can have */
	UPROPERTY(EditAnywhere, Category="Mana", meta = (ClampMin = 1))
	float MaxMana = 100.0f;

	/** Current mana remaining to this character */
	UPROPERTY(VisibleInstanceOnly, Transient, Category="Mana")
	float CurrentMana = 0.0f;

	/** Mana points regenerated per second */
	UPROPERTY(EditAnywhere, Category="Mana", meta = (ClampMin = 0))
	float ManaRegenRate = 8.0f;

	/** World time of the last refused mana spend, for HUD feedback */
	float LastManaDeniedTime = -BIG_NUMBER;

	/** Skill classes assigned to the hotkey slots */
	UPROPERTY(EditAnywhere, Category="Skills")
	TArray<TSubclassOf<AShooterSkill>> SkillSlots;

	/** True while the character is casting a skill */
	UPROPERTY(VisibleInstanceOnly, Transient, Category="Skills")
	bool bIsCasting = false;

	/** Skill slot currently being cast */
	int32 CastingSlotIndex = INDEX_NONE;

	/** Duration of the cast currently in progress */
	float CurrentCastTime = 0.0f;

	/** Timer for completing a skill cast */
	FTimerHandle CastTimer;

	/** True when casting interrupted a held trigger, so finishing the cast can resume fire */
	bool bResumeFiringAfterCast = false;

	/** Team ID for this character*/
	UPROPERTY(EditAnywhere, Category="Team")
	uint8 TeamByte = 0;

	/** Actor tag to grant this character when it dies */
	UPROPERTY(EditAnywhere, Category="Team")
	FName DeathTag = FName("Dead");

	/** Tag to pass to weapons and projectiles to identify their AI perception noise as player-generated */
	UPROPERTY(EditAnywhere, Category="Tags")
	FName PlayerTag = FName("Player");

	/** List of weapons picked up by the character */
	TArray<AShooterWeapon*> OwnedWeapons;

	/** Weapon currently equipped and ready to shoot with */
	TObjectPtr<AShooterWeapon> CurrentWeapon;

	UPROPERTY(EditAnywhere, Category ="Destruction", meta = (ClampMin = 0, ClampMax = 10, Units = "s"))
	float RespawnTime = 5.0f;

	FTimerHandle RespawnTimer;

public:

	/** Bullet count updated delegate */
	FBulletCountUpdatedDelegate OnBulletCountUpdated;

	/** Damaged delegate */
	FDamagedDelegate OnDamaged;

public:

	/** Constructor */
	AShooterCharacter();

protected:

	/** Gameplay initialization */
	virtual void BeginPlay() override;

	/** Gameplay cleanup */
	virtual void EndPlay(EEndPlayReason::Type EndPlayReason) override;

	/** Set up input action bindings */
	virtual void SetupPlayerInputComponent(UInputComponent* InputComponent) override;

public:

	/** Regenerates mana and interpolates the aim down sights zoom */
	virtual void Tick(float DeltaSeconds) override;

	/** Handle incoming damage */
	virtual float TakeDamage(float Damage, struct FDamageEvent const& DamageEvent, AController* EventInstigator, AActor* DamageCauser) override;

public:

	/** Handles aim inputs from either controls or UI interfaces */
	virtual void DoAim(float Yaw, float Pitch) override;

	/** Handles move inputs from either controls or UI interfaces */
	virtual void DoMove(float Right, float Forward)  override;

	/** Handles jump start inputs from either controls or UI interfaces */
	virtual void DoJumpStart()  override;

	/** Handles jump end inputs from either controls or UI interfaces */
	virtual void DoJumpEnd()  override;

	/** Handles start firing input */
	UFUNCTION(BlueprintCallable, Category="Input")
	void DoStartFiring();

	/** Handles stop firing input */
	UFUNCTION(BlueprintCallable, Category="Input")
	void DoStopFiring();

	/** Handles switch weapon input */
	UFUNCTION(BlueprintCallable, Category="Input")
	void DoSwitchWeapon();

	/** Handles start aiming down sights input */
	UFUNCTION(BlueprintCallable, Category="Input")
	void DoStartAiming();

	/** Handles stop aiming down sights input */
	UFUNCTION(BlueprintCallable, Category="Input")
	void DoStopAiming();

	/** Returns true while the character is aiming down sights */
	UFUNCTION(BlueprintPure, Category="Aim")
	bool IsAiming() const { return bIsAiming; }

	/** Handles skill cast input for the given skill slot */
	UFUNCTION(BlueprintCallable, Category="Input")
	void DoCastSkill(int32 SlotIndex);

	/** Console hook: casts the skill in the given 1-based slot */
	UFUNCTION(Exec)
	void CastSkill(int32 Slot);

	/** Console hook: applies direct damage to this character */
	UFUNCTION(Exec)
	void DebugDamageSelf(float Amount);

	/** Console hook: sets the current mana pool */
	UFUNCTION(Exec)
	void DebugSetMana(float Value);

public:

	//~Begin IShooterWeaponHolder interface

	/** Attaches a weapon's meshes to the owner */
	virtual void AttachWeaponMeshes(AShooterWeapon* Weapon) override;

	/** Plays the firing montage for the weapon */
	virtual void PlayFiringMontage(UAnimMontage* Montage) override;

	/** Plays a reload animation on the first person arms */
	virtual void PlayReloadAnimation(UAnimSequenceBase* Anim, float Duration) override;

	/** Returns the weapon spread scale, reduced while aiming down sights */
	virtual float GetAimVarianceScale() const override;

	/** Applies weapon recoil to the owner */
	virtual void AddWeaponRecoil(float Recoil) override;

	/** Updates the weapon's HUD with the current ammo count */
	virtual void UpdateWeaponHUD(int32 CurrentAmmo, int32 MagazineSize) override;

	/** Calculates and returns the aim location for the weapon */
	virtual FVector GetWeaponTargetLocation() override;

	/** Gives a weapon of this class to the owner */
	virtual void AddWeaponClass(const TSubclassOf<AShooterWeapon>& WeaponClass) override;

	/** Activates the passed weapon */
	virtual void OnWeaponActivated(AShooterWeapon* Weapon) override;

	/** Deactivates the passed weapon */
	virtual void OnWeaponDeactivated(AShooterWeapon* Weapon) override;

	/** Notifies the owner that the weapon cooldown has expired and it's ready to shoot again */
	virtual void OnSemiWeaponRefire() override;

	/** Consumes mana when affordable; returns true and deducts on success */
	virtual bool TryConsumeMana(float Amount) override;

	//~End IShooterWeaponHolder interface

protected:

	/** Returns true if the character already owns a weapon of the given class */
	AShooterWeapon* FindWeaponOfType(TSubclassOf<AShooterWeapon> WeaponClass) const;

	/** Called when this character's HP is depleted */
	void Die();

	/** Called to allow Blueprint code to react to this character's death */
	UFUNCTION(BlueprintImplementableEvent, Category="Shooter", meta = (DisplayName = "On Death"))
	void BP_OnDeath();

	/** Called from the respawn timer to destroy this character and force the PC to respawn */
	void OnRespawn();

	/** Called from the cast timer to spend the mana and spawn the skill */
	void FinishCasting();

	/** Aborts the cast in progress, if any */
	void CancelCast();

public:

	/** Returns true if the character is dead */
	bool IsDead() const;

	/** Sets the team ID for this character */
	void SetTeam(uint8 Team);

	/** Returns this character's health as a 0-1 fraction */
	UFUNCTION(BlueprintPure, Category="Health")
	float GetHealthPercent() const;

	/** Returns this character's current HP */
	UFUNCTION(BlueprintPure, Category="Health")
	float GetCurrentHealth() const { return CurrentHP; }

	/** Returns this character's max HP */
	UFUNCTION(BlueprintPure, Category="Health")
	float GetMaxHealth() const { return MaxHP; }

	/** Returns this character's mana as a 0-1 fraction */
	UFUNCTION(BlueprintPure, Category="Mana")
	float GetManaPercent() const;

	/** Returns this character's current mana */
	UFUNCTION(BlueprintPure, Category="Mana")
	float GetCurrentMana() const { return CurrentMana; }

	/** Returns this character's max mana */
	UFUNCTION(BlueprintPure, Category="Mana")
	float GetMaxMana() const { return MaxMana; }

	/** Returns true while the character is casting a skill */
	UFUNCTION(BlueprintPure, Category="Skills")
	bool IsCastingSkill() const { return bIsCasting; }

	/** Returns the progress of the cast in progress as a 0-1 fraction, or 0 when not casting */
	float GetCastProgress() const;

	/** Returns the display name of the skill being cast, or an empty text when not casting */
	FText GetCastingSkillName() const;

	/** Returns the number of skill slots on this character */
	int32 GetNumSkillSlots() const { return SkillSlots.Num(); }

	/** Returns the skill class in the given slot, or null if the slot is empty or out of range */
	TSubclassOf<AShooterSkill> GetSkillInSlot(int32 Index) const;

	/** Returns seconds of world time since a mana spend was last refused, or BIG_NUMBER if never */
	float GetTimeSinceManaDenied() const;

private:

	/** Interpolates the camera towards the aim or hip FOVs */
	void TickAimInterp(float DeltaSeconds);

	/** Plays an animation on the first person arms, scaled to last Duration seconds */
	void PlayArmsAnimation(UAnimSequenceBase* Anim, float Duration);
};
