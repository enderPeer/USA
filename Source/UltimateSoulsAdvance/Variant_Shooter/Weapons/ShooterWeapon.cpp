// Copyright Epic Games, Inc. All Rights Reserved.


#include "ShooterWeapon.h"
#include "Kismet/KismetMathLibrary.h"
#include "Kismet/GameplayStatics.h"
#include "Engine/World.h"
#include "ShooterProjectile.h"
#include "ShooterWeaponHolder.h"
#include "ShooterCameraShakes.h"
#include "UltimateSoulsAdvance.h"
#include "Components/SceneComponent.h"
#include "Components/PointLightComponent.h"
#include "TimerManager.h"
#include "Animation/AnimInstance.h"
#include "Components/SkeletalMeshComponent.h"
#include "GameFramework/Pawn.h"
#include "GameFramework/PlayerController.h"

AShooterWeapon::AShooterWeapon()
{
	PrimaryActorTick.bCanEverTick = true;

	// create the root
	RootComponent = CreateDefaultSubobject<USceneComponent>(TEXT("Root"));

	// create the first person mesh
	FirstPersonMesh = CreateDefaultSubobject<USkeletalMeshComponent>(TEXT("First Person Mesh"));
	FirstPersonMesh->SetupAttachment(RootComponent);

	FirstPersonMesh->SetCollisionProfileName(FName("NoCollision"));
	FirstPersonMesh->SetFirstPersonPrimitiveType(EFirstPersonPrimitiveType::FirstPerson);
	FirstPersonMesh->bOnlyOwnerSee = true;

	// create the third person mesh
	ThirdPersonMesh = CreateDefaultSubobject<USkeletalMeshComponent>(TEXT("Third Person Mesh"));
	ThirdPersonMesh->SetupAttachment(RootComponent);

	ThirdPersonMesh->SetCollisionProfileName(FName("NoCollision"));
	ThirdPersonMesh->SetFirstPersonPrimitiveType(EFirstPersonPrimitiveType::WorldSpaceRepresentation);
	ThirdPersonMesh->bOwnerNoSee = true;

	// create the muzzle flash light, off by default. It is snapped to the muzzle socket in BeginPlay
	MuzzleFlashLight = CreateDefaultSubobject<UPointLightComponent>(TEXT("Muzzle Flash Light"));
	MuzzleFlashLight->SetupAttachment(FirstPersonMesh);

	MuzzleFlashLight->SetIntensity(0.0f);
	MuzzleFlashLight->SetAttenuationRadius(300.0f);
	MuzzleFlashLight->SetLightColor(FLinearColor(1.0f, 0.71f, 0.35f));
	MuzzleFlashLight->SetCastShadows(false);

	// default per-shot camera shake for player owners
	FiringCameraShake = UShooterFireCameraShake::StaticClass();
}

void AShooterWeapon::BeginPlay()
{
	Super::BeginPlay();

	// subscribe to the owner's destroyed delegate
	GetOwner()->OnDestroyed.AddDynamic(this, &AShooterWeapon::OnOwnerDestroyed);

	// cast the weapon owner
	WeaponOwner = Cast<IShooterWeaponHolder>(GetOwner());
	PawnOwner = Cast<APawn>(GetOwner());

	// fill the first ammo clip
	CurrentBullets = MagazineSize;

	// attach the meshes to the owner
	WeaponOwner->AttachWeaponMeshes(this);

	// snap the muzzle flash light to the muzzle socket now that the mesh is set
	MuzzleFlashLight->AttachToComponent(FirstPersonMesh, FAttachmentTransformRules::SnapToTargetNotIncludingScale, MuzzleSocketName);

	// remember the resting first person mesh pose for the procedural reload dip
	BaseFirstPersonMeshRotation = FirstPersonMesh->GetRelativeRotation();

	// ticking is only needed while a procedural reload dip is animating
	SetActorTickEnabled(false);
}

void AShooterWeapon::EndPlay(EEndPlayReason::Type EndPlayReason)
{
	Super::EndPlay(EndPlayReason);

	// clear the timers
	GetWorld()->GetTimerManager().ClearTimer(RefireTimer);
	GetWorld()->GetTimerManager().ClearTimer(ReloadTimer);
	GetWorld()->GetTimerManager().ClearTimer(MuzzleFlashTimer);
}

void AShooterWeapon::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);

	// animate the procedural reload dip when no reload animation asset is assigned
	if (bProceduralReloadDip)
	{
		ReloadDipElapsed += DeltaSeconds;

		const float Alpha = FMath::Clamp(ReloadDipElapsed / FMath::Max(ReloadTime, 0.1f), 0.0f, 1.0f);

		// 0 -> 1 -> 0 curve over the reload: tilt the weapon down and roll it out
		const float Curve = FMath::Sin(Alpha * PI);

		FirstPersonMesh->SetRelativeRotation(BaseFirstPersonMeshRotation + FRotator(-35.0f * Curve, 0.0f, 20.0f * Curve));
	}
}

void AShooterWeapon::OnOwnerDestroyed(AActor* DestroyedActor)
{
	// ensure this weapon is destroyed when the owner is destroyed
	Destroy();
}

void AShooterWeapon::ActivateWeapon(const FName& OwnerTag)
{
	// save the owner tag for perception noise detection
	NoiseOwnerTag = OwnerTag;

	// unhide this weapon
	SetActorHiddenInGame(false);

	// notify the owner
	WeaponOwner->OnWeaponActivated(this);
}

void AShooterWeapon::DeactivateWeapon()
{
	// ensure we're no longer firing this weapon while deactivated
	StopFiring();

	// hide the weapon
	SetActorHiddenInGame(true);

	// notify the owner
	WeaponOwner->OnWeaponDeactivated(this);
}

void AShooterWeapon::StartFiring()
{
	// raise the firing flag. If a reload is in progress it blocks the shot,
	// but the raised flag lets FinishReload resume full auto fire for a held trigger
	bIsFiring = true;

	if (bIsReloading)
	{
		return;
	}

	// check how much time has passed since we last shot
	// this may be under the refire rate if the weapon shoots slow enough and the player is spamming the trigger
	const float TimeSinceLastShot = GetWorld()->GetTimeSeconds() - TimeOfLastShot;

	if (TimeSinceLastShot >= RefireRate)
	{
		// fire the weapon right away
		Fire();

	} else {

		// if we're full auto, schedule the next shot for when the remaining cooldown expires
		if (bFullAuto)
		{
			GetWorld()->GetTimerManager().SetTimer(RefireTimer, this, &AShooterWeapon::Fire, RefireRate - TimeSinceLastShot, false);
		}

	}
}

void AShooterWeapon::StopFiring()
{
	// lower the firing flag
	bIsFiring = false;

	// clear the refire timer
	GetWorld()->GetTimerManager().ClearTimer(RefireTimer);
}

void AShooterWeapon::Fire()
{
	// ensure the player still wants to fire. They may have let go of the trigger
	if (!bIsFiring || bIsReloading)
	{
		return;
	}

	// an empty magazine must be reloaded before it can fire again
	if (CurrentBullets <= 0)
	{
		StartReload();

		// a refused reload (not enough mana) must not stall the trigger:
		// keep retrying at the refire rate until mana regen unblocks it.
		// Fire's own held-trigger and ammo guards make the retry safe in both fire modes
		if (!bIsReloading)
		{
			GetWorld()->GetTimerManager().SetTimer(RefireTimer, this, &AShooterWeapon::Fire, RefireRate, false);
		}

		return;
	}

	// fire a projectile at the target
	FireProjectile(WeaponOwner->GetWeaponTargetLocation());

	// update the time of our last shot
	TimeOfLastShot = GetWorld()->GetTimeSeconds();

	// make noise so the AI perception system can hear us
	MakeNoise(ShotLoudness, PawnOwner, PawnOwner->GetActorLocation(), ShotNoiseRange, NoiseOwnerTag);

	// the last shot may have started a reload; the refire schedule resumes after it finishes
	if (bIsReloading)
	{
		return;
	}

	// are we full auto?
	if (bFullAuto)
	{
		// schedule the next shot
		GetWorld()->GetTimerManager().SetTimer(RefireTimer, this, &AShooterWeapon::Fire, RefireRate, false);
	} else {

		// for semi-auto weapons, schedule the cooldown notification
		GetWorld()->GetTimerManager().SetTimer(RefireTimer, this, &AShooterWeapon::FireCooldownExpired, RefireRate, false);

	}
}

void AShooterWeapon::FireCooldownExpired()
{
	// notify the owner
	WeaponOwner->OnSemiWeaponRefire();
}

void AShooterWeapon::FireProjectile(const FVector& TargetLocation)
{
	// get the projectile transform
	FTransform ProjectileTransform = CalculateProjectileSpawnTransform(TargetLocation);
	
	// spawn the projectile
	FActorSpawnParameters SpawnParams;
	SpawnParams.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
	SpawnParams.TransformScaleMethod = ESpawnActorScaleMethod::OverrideRootScale;
	SpawnParams.Owner = GetOwner();
	SpawnParams.Instigator = PawnOwner;

	AShooterProjectile* Projectile = GetWorld()->SpawnActor<AShooterProjectile>(ProjectileClass, ProjectileTransform, SpawnParams);

	// set the noise tag on the projectile
	if (Projectile)
	{
		Projectile->SetNoiseTag(NoiseOwnerTag);
	}

	// play the firing montage
	WeaponOwner->PlayFiringMontage(FiringMontage);

	// add recoil
	WeaponOwner->AddWeaponRecoil(FiringRecoil);

	// per-shot feedback: sound, muzzle flash, camera shake
	PlayFireFeedback(ProjectileTransform.GetLocation());

	// consume bullets
	--CurrentBullets;

	// update the weapon HUD
	WeaponOwner->UpdateWeaponHUD(CurrentBullets, MagazineSize);

	// if the clip is depleted, start reloading it
	if (CurrentBullets <= 0)
	{
		StartReload();
	}
}

void AShooterWeapon::StartReload()
{
	if (bIsReloading)
	{
		return;
	}

	// reloading costs mana; the owner refuses the reload when it can't afford it
	if (WeaponOwner && !WeaponOwner->TryConsumeMana(ReloadManaCost))
	{
		UE_LOG(LogUltimateSoulsAdvance, Verbose, TEXT("%s: reload refused, not enough mana"), *GetName());
		return;
	}

	bIsReloading = true;

	// no shots while reloading
	GetWorld()->GetTimerManager().ClearTimer(RefireTimer);

	const float Duration = FMath::Max(ReloadTime, 0.1f);

	// animate the owner's arms; without an asset, fall back to the procedural weapon dip
	WeaponOwner->PlayReloadAnimation(ReloadAnim, Duration);

	if (!ReloadAnim)
	{
		bProceduralReloadDip = true;
		ReloadDipElapsed = 0.0f;
		SetActorTickEnabled(true);
	}

	UE_LOG(LogUltimateSoulsAdvance, Log, TEXT("%s: magazine empty, reloading for %.1fs"), *GetName(), Duration);

	GetWorld()->GetTimerManager().SetTimer(ReloadTimer, this, &AShooterWeapon::FinishReload, Duration, false);
}

void AShooterWeapon::FinishReload()
{
	bIsReloading = false;

	// restore the weapon pose after a procedural dip
	if (bProceduralReloadDip)
	{
		bProceduralReloadDip = false;
		SetActorTickEnabled(false);
		FirstPersonMesh->SetRelativeRotation(BaseFirstPersonMeshRotation);
	}

	// refill the magazine
	CurrentBullets = MagazineSize;

	// update the weapon HUD, unless this weapon was holstered mid-reload:
	// the active weapon owns the counter, and OnWeaponActivated re-broadcasts on re-equip
	if (!IsHidden())
	{
		WeaponOwner->UpdateWeaponHUD(CurrentBullets, MagazineSize);
	}

	UE_LOG(LogUltimateSoulsAdvance, Log, TEXT("%s: reload complete, %d bullets"), *GetName(), CurrentBullets);

	// resume fire for a held trigger, and restore the semi-auto refire notification
	// that the emptying shot suppressed (AI firing loops depend on it)
	if (bIsFiring)
	{
		if (bFullAuto)
		{
			Fire();
		}
		else
		{
			FireCooldownExpired();
		}
	}
}

void AShooterWeapon::PlayFireFeedback(const FVector& MuzzleLocation)
{
	// firing sound with slight pitch variation
	if (FiringSound)
	{
		UGameplayStatics::PlaySoundAtLocation(this, FiringSound, MuzzleLocation, 1.0f, FMath::RandRange(0.94f, 1.06f));
	}

	// muzzle flash light pulse, only for the locally viewed weapon:
	// the light sits on the first person mesh, which only the owner renders
	if (MuzzleFlashIntensity > 0.0f && PawnOwner && PawnOwner->IsLocallyControlled() && Cast<APlayerController>(PawnOwner->GetController()))
	{
		MuzzleFlashLight->SetIntensity(MuzzleFlashIntensity);
		GetWorld()->GetTimerManager().SetTimer(MuzzleFlashTimer, this, &AShooterWeapon::MuzzleFlashExpired, MuzzleFlashDuration, false);
	}

	// camera shake for player owners
	if (FiringCameraShake)
	{
		if (APlayerController* PC = PawnOwner ? Cast<APlayerController>(PawnOwner->GetController()) : nullptr)
		{
			PC->ClientStartCameraShake(FiringCameraShake);
		}
	}
}

void AShooterWeapon::MuzzleFlashExpired()
{
	MuzzleFlashLight->SetIntensity(0.0f);
}

FTransform AShooterWeapon::CalculateProjectileSpawnTransform(const FVector& TargetLocation) const
{
	// find the muzzle location
	const FVector MuzzleLoc = FirstPersonMesh->GetSocketLocation(MuzzleSocketName);

	// calculate the spawn location ahead of the muzzle
	const FVector SpawnLoc = MuzzleLoc + ((TargetLocation - MuzzleLoc).GetSafeNormal() * MuzzleOffset);

	// find the aim rotation vector while applying some variance to the target.
	// the owner scales the variance down while aiming down sights
	const float ScaledVariance = AimVariance * WeaponOwner->GetAimVarianceScale();
	const FRotator AimRot = UKismetMathLibrary::FindLookAtRotation(SpawnLoc, TargetLocation + (UKismetMathLibrary::RandomUnitVector() * ScaledVariance));

	// return the built transform
	return FTransform(AimRot, SpawnLoc, FVector::OneVector);
}

const TSubclassOf<UAnimInstance>& AShooterWeapon::GetFirstPersonAnimInstanceClass() const
{
	return FirstPersonAnimInstanceClass;
}

const TSubclassOf<UAnimInstance>& AShooterWeapon::GetThirdPersonAnimInstanceClass() const
{
	return ThirdPersonAnimInstanceClass;
}
