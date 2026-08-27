// Copyright Epic Games, Inc. All Rights Reserved.


#include "ShooterCharacter.h"
#include "ShooterWeapon.h"
#include "Skills/ShooterSkill.h"
#include "Skills/ShooterSkill_FireTornado.h"
#include "Skills/ShooterSkill_Meteor.h"
#include "EnhancedInputComponent.h"
#include "Components/InputComponent.h"
#include "Components/PawnNoiseEmitterComponent.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "Components/SkeletalMeshComponent.h"
#include "Components/CapsuleComponent.h"
#include "Engine/DamageEvents.h"
#include "Engine/World.h"
#include "Camera/CameraComponent.h"
#include "Animation/AnimInstance.h"
#include "Animation/AnimMontage.h"
#include "TimerManager.h"
#include "ShooterGameMode.h"
#include "UltimateSoulsAdvance.h"

AShooterCharacter::AShooterCharacter()
{
	// tick to interpolate the aim down sights zoom
	PrimaryActorTick.bCanEverTick = true;

	// create the noise emitter component
	PawnNoiseEmitter = CreateDefaultSubobject<UPawnNoiseEmitterComponent>(TEXT("Pawn Noise Emitter"));

	// configure movement
	GetCharacterMovement()->RotationRate = FRotator(0.0f, 600.0f, 0.0f);

	// set up the skill hotkey slots
	SkillSlots.Init(nullptr, 9);
	SkillSlots[0] = AShooterSkill_FireTornado::StaticClass();
	SkillSlots[1] = AShooterSkill_Meteor::StaticClass();

	SkillActions.Init(nullptr, 9);
}

void AShooterCharacter::BeginPlay()
{
	Super::BeginPlay();

	// reset HP to max
	CurrentHP = MaxHP;

	// reset mana to max
	CurrentMana = MaxMana;

	// remember the resting camera FOVs so aiming can return to them
	DefaultFOV = GetFirstPersonCameraComponent()->FieldOfView;
	DefaultFirstPersonFOV = GetFirstPersonCameraComponent()->FirstPersonFieldOfView;

	// update the HUD
	OnDamaged.Broadcast(1.0f);
}

void AShooterCharacter::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);

	// regenerate mana
	if (!IsDead())
	{
		CurrentMana = FMath::Min(CurrentMana + (ManaRegenRate * DeltaSeconds), MaxMana);
	}

	TickAimInterp(DeltaSeconds);
}

void AShooterCharacter::TickAimInterp(float DeltaSeconds)
{
	// smoothly interpolate the camera towards the aim or hip FOVs
	UCameraComponent* Camera = GetFirstPersonCameraComponent();

	const float TargetFOV = bIsAiming ? AimFOV : DefaultFOV;
	const float TargetFirstPersonFOV = bIsAiming ? AimFirstPersonFOV : DefaultFirstPersonFOV;

	// leave the camera alone once it has settled at the hip FOV,
	// so other systems can drive FOV without being fought every frame
	if (!bIsAiming && FMath::IsNearlyEqual(Camera->FieldOfView, TargetFOV, 0.05f) && FMath::IsNearlyEqual(Camera->FirstPersonFieldOfView, TargetFirstPersonFOV, 0.05f))
	{
		return;
	}

	Camera->SetFieldOfView(FMath::FInterpTo(Camera->FieldOfView, TargetFOV, DeltaSeconds, AimInterpSpeed));
	Camera->FirstPersonFieldOfView = FMath::FInterpTo(Camera->FirstPersonFieldOfView, TargetFirstPersonFOV, DeltaSeconds, AimInterpSpeed);
}

void AShooterCharacter::EndPlay(EEndPlayReason::Type EndPlayReason)
{
	Super::EndPlay(EndPlayReason);

	// clear the respawn timer
	GetWorld()->GetTimerManager().ClearTimer(RespawnTimer);

	// abort any cast in progress
	CancelCast();
}

void AShooterCharacter::SetupPlayerInputComponent(UInputComponent* PlayerInputComponent)
{
	// base class handles move, aim and jump inputs
	Super::SetupPlayerInputComponent(PlayerInputComponent);

	// Set up action bindings
	if (UEnhancedInputComponent* EnhancedInputComponent = Cast<UEnhancedInputComponent>(PlayerInputComponent))
	{
		// Firing
		EnhancedInputComponent->BindAction(FireAction, ETriggerEvent::Started, this, &AShooterCharacter::DoStartFiring);
		EnhancedInputComponent->BindAction(FireAction, ETriggerEvent::Completed, this, &AShooterCharacter::DoStopFiring);

		// Switch weapon
		EnhancedInputComponent->BindAction(SwitchWeaponAction, ETriggerEvent::Triggered, this, &AShooterCharacter::DoSwitchWeapon);

		// Aiming down sights
		if (AimAction)
		{
			EnhancedInputComponent->BindAction(AimAction, ETriggerEvent::Started, this, &AShooterCharacter::DoStartAiming);
			EnhancedInputComponent->BindAction(AimAction, ETriggerEvent::Completed, this, &AShooterCharacter::DoStopAiming);
		}

		// Skill casting
		for (int32 SlotIndex = 0; SlotIndex < SkillActions.Num(); ++SlotIndex)
		{
			if (SkillActions[SlotIndex])
			{
				EnhancedInputComponent->BindAction(SkillActions[SlotIndex], ETriggerEvent::Started, this, &AShooterCharacter::DoCastSkill, SlotIndex);
			}
		}
	}

}

float AShooterCharacter::TakeDamage(float Damage, struct FDamageEvent const& DamageEvent, AController* EventInstigator, AActor* DamageCauser)
{
	// ignore if already dead
	if (CurrentHP <= 0.0f)
	{
		return 0.0f;
	}

	// Reduce HP, never below zero
	CurrentHP = FMath::Max(CurrentHP - Damage, 0.0f);

	// Have we depleted HP?
	if (CurrentHP <= 0.0f)
	{
		Die();
	}

	// update the HUD
	OnDamaged.Broadcast(FMath::Max(0.0f, CurrentHP / MaxHP));

	return Damage;
}

void AShooterCharacter::DoAim(float Yaw, float Pitch)
{
	// only route inputs if the character is not dead
	if (!IsDead())
	{
		// lower the look sensitivity while aiming down sights
		const float LookScale = bIsAiming ? AimLookScale : 1.0f;

		Super::DoAim(Yaw * LookScale, Pitch * LookScale);
	}
}

void AShooterCharacter::DoMove(float Right, float Forward)
{
	// only route inputs if the character is not dead
	if (!IsDead())
	{
		Super::DoMove(Right, Forward);
	}
}

void AShooterCharacter::DoJumpStart()
{
	// only route inputs if the character is not dead
	if (!IsDead())
	{
		Super::DoJumpStart();
	}
}

void AShooterCharacter::DoJumpEnd()
{
	// only route inputs if the character is not dead
	if (!IsDead())
	{
		Super::DoJumpEnd();
	}
}

void AShooterCharacter::DoStartFiring()
{
	// fire the current weapon, unless a cast is in progress
	if (CurrentWeapon && !IsDead() && !bIsCasting)
	{
		CurrentWeapon->StartFiring();
	}
}

void AShooterCharacter::DoStopFiring()
{
	// the trigger is no longer held, so a cast in progress must not resume fire
	bResumeFiringAfterCast = false;

	// stop firing the current weapon
	if (CurrentWeapon && !IsDead())
	{
		CurrentWeapon->StopFiring();
	}
}

void AShooterCharacter::DoSwitchWeapon()
{
	// ensure we have at least two weapons two switch between
	if (OwnedWeapons.Num() > 1 && !IsDead())
	{
		// deactivate the old weapon
		CurrentWeapon->DeactivateWeapon();

		// find the index of the current weapon in the owned list
		int32 WeaponIndex = OwnedWeapons.Find(CurrentWeapon);

		// is this the last weapon?
		if (WeaponIndex == OwnedWeapons.Num() - 1)
		{
			// loop back to the beginning of the array
			WeaponIndex = 0;
		}
		else {
			// select the next weapon index
			++WeaponIndex;
		}

		// set the new weapon as current
		CurrentWeapon = OwnedWeapons[WeaponIndex];

		// activate the new weapon
		CurrentWeapon->ActivateWeapon(PlayerTag);
	}
}

void AShooterCharacter::DoStartAiming()
{
	if (!IsDead())
	{
		bIsAiming = true;
	}
}

void AShooterCharacter::DoStopAiming()
{
	bIsAiming = false;
}

void AShooterCharacter::DoCastSkill(int32 SlotIndex)
{
	// only one cast at a time
	if (IsDead() || bIsCasting)
	{
		return;
	}

	// ensure the slot has a skill assigned
	if (!SkillSlots.IsValidIndex(SlotIndex) || !SkillSlots[SlotIndex])
	{
		UE_LOG(LogUltimateSoulsAdvance, Log, TEXT("%s: skill slot %d is empty"), *GetName(), SlotIndex);
		return;
	}

	const AShooterSkill* SkillCDO = SkillSlots[SlotIndex]->GetDefaultObject<AShooterSkill>();

	// affordability is checked up front, but the mana is only spent when the cast completes
	if (CurrentMana < SkillCDO->ManaCost)
	{
		LastManaDeniedTime = GetWorld()->GetTimeSeconds();

		UE_LOG(LogUltimateSoulsAdvance, Log, TEXT("%s: not enough mana to cast %s"), *GetName(), *SkillCDO->SkillName.ToString());
		return;
	}

	// casting interrupts firing; remember a held trigger so finishing the cast can resume it
	bResumeFiringAfterCast = CurrentWeapon && CurrentWeapon->IsFiring();

	if (CurrentWeapon)
	{
		CurrentWeapon->StopFiring();
	}

	// raise the casting state and play the cast animation on the arms
	bIsCasting = true;
	CastingSlotIndex = SlotIndex;
	CurrentCastTime = FMath::Max(SkillCDO->CastTime, 0.1f);

	PlayArmsAnimation(SkillCDO->CastAnim, CurrentCastTime);

	// schedule the cast completion
	GetWorld()->GetTimerManager().SetTimer(CastTimer, this, &AShooterCharacter::FinishCasting, CurrentCastTime, false);

	UE_LOG(LogUltimateSoulsAdvance, Log, TEXT("%s: casting %s for %.1fs"), *GetName(), *SkillCDO->SkillName.ToString(), CurrentCastTime);
}

void AShooterCharacter::CastSkill(int32 Slot)
{
	// console slots are 1-based to match the hotkeys
	DoCastSkill(Slot - 1);
}

void AShooterCharacter::DebugDamageSelf(float Amount)
{
	TakeDamage(Amount, FDamageEvent(), nullptr, this);
}

void AShooterCharacter::DebugSetMana(float Value)
{
	CurrentMana = FMath::Clamp(Value, 0.0f, MaxMana);
}

void AShooterCharacter::AttachWeaponMeshes(AShooterWeapon* Weapon)
{
	const FAttachmentTransformRules AttachmentRule(EAttachmentRule::SnapToTarget, false);

	// attach the weapon actor
	Weapon->AttachToActor(this, AttachmentRule);

	// attach the weapon meshes
	Weapon->GetFirstPersonMesh()->AttachToComponent(GetFirstPersonMesh(), AttachmentRule, FirstPersonWeaponSocket);
	Weapon->GetThirdPersonMesh()->AttachToComponent(GetMesh(), AttachmentRule, FirstPersonWeaponSocket);
	
}

void AShooterCharacter::PlayFiringMontage(UAnimMontage* Montage)
{
	// play the montage on the first person arms
	if (Montage)
	{
		if (UAnimInstance* AnimInstance = GetFirstPersonMesh()->GetAnimInstance())
		{
			AnimInstance->Montage_Play(Montage);
		}
	}
}

void AShooterCharacter::PlayReloadAnimation(UAnimSequenceBase* Anim, float Duration)
{
	PlayArmsAnimation(Anim, Duration);
}

void AShooterCharacter::PlayArmsAnimation(UAnimSequenceBase* Anim, float Duration)
{
	if (!Anim)
	{
		return;
	}

	if (UAnimInstance* AnimInstance = GetFirstPersonMesh()->GetAnimInstance())
	{
		// scale the animation so it covers the whole duration
		const float AnimLength = Anim->GetPlayLength();
		const float PlayRate = (Duration > 0.0f && AnimLength > 0.0f) ? AnimLength / Duration : 1.0f;

		if (UAnimMontage* Montage = Cast<UAnimMontage>(Anim))
		{
			AnimInstance->Montage_Play(Montage, PlayRate);
		}
		else
		{
			AnimInstance->PlaySlotAnimationAsDynamicMontage(Anim, ReloadAnimSlot, 0.1f, 0.1f, PlayRate);
		}
	}
}

float AShooterCharacter::GetAimVarianceScale() const
{
	// tighter spread while aiming down sights
	return bIsAiming ? AimSpreadScale : 1.0f;
}

void AShooterCharacter::AddWeaponRecoil(float Recoil)
{
	// apply the recoil as pitch input, with a slight random horizontal jitter for feel
	AddControllerPitchInput(Recoil);

	if (RecoilYawJitterScale > 0.0f)
	{
		AddControllerYawInput(Recoil * FMath::RandRange(-RecoilYawJitterScale, RecoilYawJitterScale));
	}
}

void AShooterCharacter::UpdateWeaponHUD(int32 CurrentAmmo, int32 MagazineSize)
{
	OnBulletCountUpdated.Broadcast(MagazineSize, CurrentAmmo);
}

FVector AShooterCharacter::GetWeaponTargetLocation()
{
	// trace ahead from the camera viewpoint
	FHitResult OutHit;

	const FVector Start = GetFirstPersonCameraComponent()->GetComponentLocation();
	const FVector End = Start + (GetFirstPersonCameraComponent()->GetForwardVector() * MaxAimDistance);

	FCollisionQueryParams QueryParams;
	QueryParams.AddIgnoredActor(this);

	GetWorld()->LineTraceSingleByChannel(OutHit, Start, End, ECC_Visibility, QueryParams);

	// return either the impact point or the trace end
	return OutHit.bBlockingHit ? OutHit.ImpactPoint : OutHit.TraceEnd;
}

void AShooterCharacter::AddWeaponClass(const TSubclassOf<AShooterWeapon>& WeaponClass)
{
	// do we already own this weapon?
	AShooterWeapon* OwnedWeapon = FindWeaponOfType(WeaponClass);

	if (!OwnedWeapon)
	{
		// spawn the new weapon
		FActorSpawnParameters SpawnParams;
		SpawnParams.Owner = this;
		SpawnParams.Instigator = this;
		SpawnParams.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
		SpawnParams.TransformScaleMethod = ESpawnActorScaleMethod::MultiplyWithRoot;

		AShooterWeapon* AddedWeapon = GetWorld()->SpawnActor<AShooterWeapon>(WeaponClass, GetActorTransform(), SpawnParams);

		if (AddedWeapon)
		{
			// add the weapon to the owned list
			OwnedWeapons.Add(AddedWeapon);

			// if we have an existing weapon, deactivate it
			if (CurrentWeapon)
			{
				CurrentWeapon->DeactivateWeapon();
			}

			// switch to the new weapon
			CurrentWeapon = AddedWeapon;
			CurrentWeapon->ActivateWeapon(PlayerTag);
		}
	}
}

void AShooterCharacter::OnWeaponActivated(AShooterWeapon* Weapon)
{
	// update the bullet counter
	OnBulletCountUpdated.Broadcast(Weapon->GetMagazineSize(), Weapon->GetBulletCount());

	// set the character mesh AnimInstances
	GetFirstPersonMesh()->SetAnimInstanceClass(Weapon->GetFirstPersonAnimInstanceClass());
	GetMesh()->SetAnimInstanceClass(Weapon->GetThirdPersonAnimInstanceClass());
}

void AShooterCharacter::OnWeaponDeactivated(AShooterWeapon* Weapon)
{
	// unused
}

void AShooterCharacter::OnSemiWeaponRefire()
{
	// unused
}

bool AShooterCharacter::TryConsumeMana(float Amount)
{
	if (CurrentMana >= Amount)
	{
		CurrentMana -= Amount;
		return true;
	}

	// stamp the refusal so the HUD can flash the mana bar
	LastManaDeniedTime = GetWorld()->GetTimeSeconds();

	return false;
}

AShooterWeapon* AShooterCharacter::FindWeaponOfType(TSubclassOf<AShooterWeapon> WeaponClass) const
{
	// check each owned weapon
	for (AShooterWeapon* Weapon : OwnedWeapons)
	{
		if (Weapon->IsA(WeaponClass))
		{
			return Weapon;
		}
	}

	// weapon not found
	return nullptr;

}

void AShooterCharacter::Die()
{
	// drop out of aiming
	bIsAiming = false;

	// abort any cast in progress
	CancelCast();

	// deactivate the weapon
	if (IsValid(CurrentWeapon))
	{
		CurrentWeapon->DeactivateWeapon();
	}

	// increment the team score
	if (AShooterGameMode* GM = Cast<AShooterGameMode>(GetWorld()->GetAuthGameMode()))
	{
		GM->IncrementTeamScore(TeamByte);
	}

	// grant the death tag to the character
	Tags.Add(DeathTag);
		
	// stop character movement
	GetCharacterMovement()->StopMovementImmediately();
	GetCharacterMovement()->DisableMovement();

	// disable collision
	GetCapsuleComponent()->SetCollisionEnabled(ECollisionEnabled::NoCollision);

	// disable controls
	DisableInput(nullptr);

	// reset the bullet counter UI
	OnBulletCountUpdated.Broadcast(0, 0);

	// call the BP handler
	BP_OnDeath();

	// schedule character respawn
	GetWorld()->GetTimerManager().SetTimer(RespawnTimer, this, &AShooterCharacter::OnRespawn, RespawnTime, false);
}

void AShooterCharacter::OnRespawn()
{
	// destroy the character to force the PC to respawn
	Destroy();
}

void AShooterCharacter::FinishCasting()
{
	// lower the casting state
	bIsCasting = false;

	const int32 SlotIndex = CastingSlotIndex;
	CastingSlotIndex = INDEX_NONE;

	// dead characters finish nothing
	if (IsDead())
	{
		return;
	}

	// re-validate the slot; it may have been edited mid-cast
	if (!SkillSlots.IsValidIndex(SlotIndex) || !SkillSlots[SlotIndex])
	{
		return;
	}

	const AShooterSkill* SkillCDO = SkillSlots[SlotIndex]->GetDefaultObject<AShooterSkill>();

	// mana is spent at cast completion; a reload may have drained it mid-cast
	if (!TryConsumeMana(SkillCDO->ManaCost))
	{
		UE_LOG(LogUltimateSoulsAdvance, Log, TEXT("%s: %s fizzles, not enough mana"), *GetName(), *SkillCDO->SkillName.ToString());
	}
	else
	{
		// spawn the skill actor
		const FTransform SpawnTM = SkillCDO->ComputeSpawnTransform(this);

		FActorSpawnParameters SpawnParams;
		SpawnParams.Owner = this;
		SpawnParams.Instigator = this;
		SpawnParams.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;

		GetWorld()->SpawnActor<AShooterSkill>(SkillSlots[SlotIndex], SpawnTM, SpawnParams);

		UE_LOG(LogUltimateSoulsAdvance, Log, TEXT("%s: cast %s"), *GetName(), *SkillCDO->SkillName.ToString());
	}

	// resume fire for a trigger held across the cast
	if (bResumeFiringAfterCast && CurrentWeapon)
	{
		CurrentWeapon->StartFiring();
	}

	bResumeFiringAfterCast = false;
}

void AShooterCharacter::CancelCast()
{
	GetWorld()->GetTimerManager().ClearTimer(CastTimer);

	// stop the cast animation on the arms
	if (bIsCasting)
	{
		if (UAnimInstance* AnimInstance = GetFirstPersonMesh()->GetAnimInstance())
		{
			AnimInstance->Montage_Stop(0.1f);
		}
	}

	bIsCasting = false;
	CastingSlotIndex = INDEX_NONE;
	bResumeFiringAfterCast = false;
}

bool AShooterCharacter::IsDead() const
{
	// the character is dead if their current HP drops to zero
	return CurrentHP <= 0.0f;
}

void AShooterCharacter::SetTeam(uint8 Team)
{
	TeamByte = Team;
}

float AShooterCharacter::GetHealthPercent() const
{
	return (MaxHP > 0.0f) ? FMath::Clamp(CurrentHP / MaxHP, 0.0f, 1.0f) : 0.0f;
}

float AShooterCharacter::GetManaPercent() const
{
	return (MaxMana > 0.0f) ? FMath::Clamp(CurrentMana / MaxMana, 0.0f, 1.0f) : 0.0f;
}

float AShooterCharacter::GetCastProgress() const
{
	if (!bIsCasting || CurrentCastTime <= 0.0f)
	{
		return 0.0f;
	}

	return FMath::Clamp(GetWorldTimerManager().GetTimerElapsed(CastTimer) / CurrentCastTime, 0.0f, 1.0f);
}

FText AShooterCharacter::GetCastingSkillName() const
{
	if (bIsCasting && SkillSlots.IsValidIndex(CastingSlotIndex) && SkillSlots[CastingSlotIndex])
	{
		return SkillSlots[CastingSlotIndex]->GetDefaultObject<AShooterSkill>()->SkillName;
	}

	return FText::GetEmpty();
}

TSubclassOf<AShooterSkill> AShooterCharacter::GetSkillInSlot(int32 Index) const
{
	return SkillSlots.IsValidIndex(Index) ? SkillSlots[Index] : nullptr;
}

float AShooterCharacter::GetTimeSinceManaDenied() const
{
	// a negative stamp means no mana spend was ever refused
	if (LastManaDeniedTime < 0.0f)
	{
		return BIG_NUMBER;
	}

	return GetWorld()->GetTimeSeconds() - LastManaDeniedTime;
}
