// Copyright Epic Games, Inc. All Rights Reserved.


#include "Variant_Shooter/Enemies/BlackKnight.h"
#include "AIController.h"
#include "Animation/AnimInstance.h"
#include "Animation/AnimSequenceBase.h"
#include "Components/CapsuleComponent.h"
#include "Components/PointLightComponent.h"
#include "Components/SkeletalMeshComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/SkeletalMesh.h"
#include "Engine/StaticMesh.h"
#include "Engine/World.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "GameFramework/DamageType.h"
#include "Kismet/GameplayStatics.h"
#include "Materials/MaterialInterface.h"
#include "ShooterGameMode.h"
#include "TimerManager.h"
#include "UObject/ConstructorHelpers.h"
#include "UltimateSoulsAdvance.h"
#include "Variant_Shooter/Enemies/BlackKnightController.h"

ABlackKnight::ABlackKnight()
{
	PrimaryActorTick.bCanEverTick = true;

	// the knight is always AI controlled, even when spawned at runtime
	AutoPossessAI = EAutoPossessAI::PlacedInWorldOrSpawned;
	AIControllerClass = ABlackKnightController::StaticClass();

	// face the move direction instead of the controller rotation
	bUseControllerRotationYaw = false;
	GetCharacterMovement()->bOrientRotationToMovement = true;
	GetCharacterMovement()->RotationRate = FRotator(0.0f, 600.0f, 0.0f);
	GetCharacterMovement()->MaxWalkSpeed = ChaseSpeed;

	// set up the mannequin mesh
	static ConstructorHelpers::FObjectFinder<USkeletalMesh> MannequinMesh(TEXT("/Game/Characters/Mannequins/Meshes/SKM_Manny_Simple.SKM_Manny_Simple"));
	if (MannequinMesh.Object)
	{
		GetMesh()->SetSkeletalMesh(MannequinMesh.Object);
	}

	static ConstructorHelpers::FClassFinder<UAnimInstance> AnimClass(TEXT("/Game/Characters/Mannequins/Anims/Unarmed/ABP_Unarmed"));
	if (AnimClass.Class)
	{
		GetMesh()->SetAnimInstanceClass(AnimClass.Class);
	}

	GetMesh()->SetRelativeLocationAndRotation(FVector(0.0f, 0.0f, -96.0f), FRotator(0.0f, -90.0f, 0.0f));

	// load the knight material. It's applied to the mesh sections on BeginPlay
	static ConstructorHelpers::FObjectFinder<UMaterialInterface> KnightMaterialFinder(TEXT("/Game/Variant_Shooter/Enemies/MI_BlackKnight.MI_BlackKnight"));
	if (KnightMaterialFinder.Object)
	{
		KnightMaterial = KnightMaterialFinder.Object;
	}

	// create the sword mesh
	SwordMesh = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("Sword Mesh"));
	SwordMesh->SetupAttachment(GetMesh(), FName("HandGrip_R"));

	SwordMesh->SetCollisionProfileName(FName("NoCollision"));
	SwordMesh->SetRelativeLocationAndRotation(FVector(30.0f, 0.0f, 0.0f), FRotator(-90.0f, 0.0f, 0.0f));
	SwordMesh->SetRelativeScale3D(FVector(0.045f, 0.02f, 1.3f));

	static ConstructorHelpers::FObjectFinder<UStaticMesh> CubeMesh(TEXT("/Engine/BasicShapes/Cube.Cube"));
	if (CubeMesh.Object)
	{
		SwordMesh->SetStaticMesh(CubeMesh.Object);
	}

	if (KnightMaterial)
	{
		SwordMesh->SetMaterial(0, KnightMaterial);
	}

	// create the telegraph warning light
	TelegraphLight = CreateDefaultSubobject<UPointLightComponent>(TEXT("Telegraph Light"));
	TelegraphLight->SetupAttachment(RootComponent);

	TelegraphLight->SetRelativeLocation(FVector(0.0f, 0.0f, 40.0f));
	TelegraphLight->SetIntensity(8000.0f);
	TelegraphLight->SetAttenuationRadius(500.0f);
	TelegraphLight->SetLightColor(FLinearColor(1.0f, 0.1f, 0.05f));
	TelegraphLight->SetCastShadows(false);
	TelegraphLight->SetVisibility(false);

	// set the attack animation defaults
	static ConstructorHelpers::FObjectFinder<UAnimSequenceBase> TelegraphAnimFinder(TEXT("/Game/Characters/Mannequins/Anims/Unarmed/Attack/MM_ChargedAttack.MM_ChargedAttack"));
	if (TelegraphAnimFinder.Object)
	{
		TelegraphAnim = TelegraphAnimFinder.Object;
	}

	static ConstructorHelpers::FObjectFinder<UAnimSequenceBase> StrikeAnimFinder(TEXT("/Game/Characters/Mannequins/Anims/Unarmed/Attack/MM_Attack_01.MM_Attack_01"));
	if (StrikeAnimFinder.Object)
	{
		StrikeAnim = StrikeAnimFinder.Object;
	}

	// set the default melee damage type
	MeleeDamageType = UDamageType::StaticClass();
}

void ABlackKnight::BeginPlay()
{
	Super::BeginPlay();

	// initialize HP and movement speed from the configured values
	CurrentHP = MaxHP;
	GetCharacterMovement()->MaxWalkSpeed = ChaseSpeed;

	// remember the spawn point. The knight defends its neighborhood and returns here
	HomeLocation = GetActorLocation();

	// cover every mesh section with the knight material
	if (KnightMaterial)
	{
		for (int32 i = 0; i < GetMesh()->GetNumMaterials(); ++i)
		{
			GetMesh()->SetMaterial(i, KnightMaterial);
		}
	}

	UE_LOG(LogUltimateSoulsAdvance, Log, TEXT("%s: spawned with %.0f HP"), *GetName(), CurrentHP);
}

void ABlackKnight::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	Super::EndPlay(EndPlayReason);

	// clear all timers
	FTimerManager& TimerManager = GetWorld()->GetTimerManager();
	TimerManager.ClearTimer(TelegraphTimer);
	TimerManager.ClearTimer(StrikeTimer);
	TimerManager.ClearTimer(RecoverTimer);
	TimerManager.ClearTimer(DeathTimer);
}

void ABlackKnight::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);

	// dead knights no longer think
	if (bIsDead)
	{
		return;
	}

	APawn* Target = AcquireTarget();

	switch (CurrentState)
	{
	case EKnightState::Idle:

		// start chasing as soon as a target is available
		if (Target)
		{
			CurrentState = EKnightState::Chase;
			TimeSinceRepath = RepathInterval;
			break;
		}

		// walk back to the spawn point if the last chase dragged us away
		if (FVector::Dist2D(GetActorLocation(), HomeLocation) > 150.0f)
		{
			TimeSinceRepath += DeltaSeconds;
			if (TimeSinceRepath >= RepathInterval)
			{
				TimeSinceRepath = 0.0f;
				IssueReturnHome();
			}
		}
		break;

	case EKnightState::Chase:

		// lost the target?
		if (!Target)
		{
			CurrentState = EKnightState::Idle;
			TimeSinceRepath = RepathInterval;

			if (AController* KnightController = GetController())
			{
				KnightController->StopMovement();
			}
			break;
		}

		// close enough to attack, at a reachable height?
		if (FVector::Dist2D(GetActorLocation(), Target->GetActorLocation()) <= AttackRange
			&& FMath::Abs(Target->GetActorLocation().Z - GetActorLocation().Z) <= MeleeHeightTolerance)
		{
			BeginTelegraph();
			break;
		}

		// refresh the move request at a fixed cadence so it keeps tracking the target
		TimeSinceRepath += DeltaSeconds;
		if (TimeSinceRepath >= RepathInterval)
		{
			TimeSinceRepath = 0.0f;
			IssueChase(Target);
		}
		break;

	case EKnightState::Telegraph:

		// keep the wind-up facing the target
		if (Target)
		{
			const FVector ToTarget = Target->GetActorLocation() - GetActorLocation();
			const FRotator DesiredRotation(0.0f, ToTarget.Rotation().Yaw, 0.0f);
			SetActorRotation(FMath::RInterpTo(GetActorRotation(), DesiredRotation, DeltaSeconds, 8.0f));
		}
		break;

	case EKnightState::Strike:
		break;
	}
}

float ABlackKnight::TakeDamage(float Damage, struct FDamageEvent const& DamageEvent, AController* EventInstigator, AActor* DamageCauser)
{
	// ignore if already dead
	if (bIsDead)
	{
		return 0.0f;
	}

	// Reduce HP
	CurrentHP -= Damage;

	// Have we depleted HP?
	if (CurrentHP <= 0.0f)
	{
		Die();
	}

	return Damage;
}

APawn* ABlackKnight::AcquireTarget() const
{
	APawn* PlayerPawn = UGameplayStatics::GetPlayerPawn(this, 0);

	// is there a live player to chase?
	if (!IsValid(PlayerPawn) || PlayerPawn->ActorHasTag(TargetDeadTag))
	{
		return nullptr;
	}

	// is the player inside the aggro radius? Measured from home so the chase stays leashed to the spawn area
	if (FVector::Dist(HomeLocation, PlayerPawn->GetActorLocation()) > AggroRadius)
	{
		return nullptr;
	}

	return PlayerPawn;
}

void ABlackKnight::IssueChase(APawn* Target)
{
	if (AAIController* KnightController = Cast<AAIController>(GetController()))
	{
		// straight-line move. The map has no navmesh, so pathfinding must stay off
		KnightController->MoveToActor(Target, AttackRange * 0.6f, true, false);
	}
}

void ABlackKnight::IssueReturnHome()
{
	if (AAIController* KnightController = Cast<AAIController>(GetController()))
	{
		// straight-line move. The map has no navmesh, so pathfinding must stay off
		KnightController->MoveToLocation(HomeLocation, 50.0f, true, false);
	}
}

void ABlackKnight::BeginTelegraph()
{
	CurrentState = EKnightState::Telegraph;

	// halt the chase
	if (AController* KnightController = GetController())
	{
		KnightController->StopMovement();
	}

	// play the wind-up, stretched to cover the whole telegraph
	PlayAttackAnimation(TelegraphAnim, TelegraphTime);

	// warn the player
	TelegraphLight->SetVisibility(true);

	// schedule the strike
	GetWorld()->GetTimerManager().SetTimer(TelegraphTimer, this, &ABlackKnight::BeginStrike, TelegraphTime, false);

	UE_LOG(LogUltimateSoulsAdvance, Log, TEXT("%s: telegraphing attack"), *GetName());
}

void ABlackKnight::BeginStrike()
{
	CurrentState = EKnightState::Strike;

	// the warning is over
	TelegraphLight->SetVisibility(false);

	// play the swing, scaled to cover the recovery
	PlayAttackAnimation(StrikeAnim, StrikeRecoverTime);

	// schedule the damage application and the recovery
	FTimerManager& TimerManager = GetWorld()->GetTimerManager();

	if (StrikeDamageDelay > 0.0f)
	{
		TimerManager.SetTimer(StrikeTimer, this, &ABlackKnight::ApplyStrikeDamage, StrikeDamageDelay, false);
	}
	else
	{
		ApplyStrikeDamage();
	}

	TimerManager.SetTimer(RecoverTimer, this, &ABlackKnight::FinishStrike, StrikeRecoverTime, false);
}

void ABlackKnight::ApplyStrikeDamage()
{
	APawn* Target = AcquireTarget();

	// did the target die or escape during the swing?
	if (!Target)
	{
		UE_LOG(LogUltimateSoulsAdvance, Log, TEXT("%s: strike missed, no target"), *GetName());
		return;
	}

	const FVector ToTarget = Target->GetActorLocation() - GetActorLocation();
	const float Distance = FVector::Dist2D(GetActorLocation(), Target->GetActorLocation());

	// require the target within reach, at striking height, and inside the frontal arc
	const float FacingDot = FVector::DotProduct(GetActorForwardVector().GetSafeNormal2D(), ToTarget.GetSafeNormal2D());

	if (Distance > AttackRange * 1.3f || FMath::Abs(ToTarget.Z) > MeleeHeightTolerance || FacingDot < FMath::Cos(FMath::DegreesToRadians(75.0f)))
	{
		UE_LOG(LogUltimateSoulsAdvance, Log, TEXT("%s: strike missed at %.0f uu"), *GetName(), Distance);
		return;
	}

	// skip targets behind blocking geometry so strikes can't land through walls
	FCollisionQueryParams OcclusionParams;
	OcclusionParams.AddIgnoredActor(this);
	OcclusionParams.AddIgnoredActor(Target);

	FHitResult OcclusionHit;

	if (GetWorld()->LineTraceSingleByChannel(OcclusionHit, GetActorLocation() + FVector(0.0f, 0.0f, 50.0f), Target->GetActorLocation(), ECC_Visibility, OcclusionParams))
	{
		UE_LOG(LogUltimateSoulsAdvance, Log, TEXT("%s: strike missed, %s is occluded"), *GetName(), *Target->GetName());
		return;
	}

	UGameplayStatics::ApplyDamage(Target, MeleeDamage, GetController(), this, MeleeDamageType);

	// let hearing-sensitive AI know about the hit
	MakeNoise(1.0f, this, GetActorLocation());

	UE_LOG(LogUltimateSoulsAdvance, Log, TEXT("%s: strike hit %s at %.0f uu"), *GetName(), *Target->GetName(), Distance);
}

void ABlackKnight::FinishStrike()
{
	// resume the chase. The next tick re-evaluates the situation
	CurrentState = EKnightState::Chase;
	TimeSinceRepath = RepathInterval;
}

void ABlackKnight::PlayAttackAnimation(UAnimSequenceBase* Anim, float Duration)
{
	if (!Anim)
	{
		return;
	}

	if (UAnimInstance* AnimInstance = GetMesh()->GetAnimInstance())
	{
		// scale the animation so it covers the whole duration
		const float AnimLength = Anim->GetPlayLength();
		const float PlayRate = (Duration > 0.0f && AnimLength > 0.0f) ? AnimLength / Duration : 1.0f;

		AnimInstance->PlaySlotAnimationAsDynamicMontage(Anim, AttackAnimSlot, 0.1f, 0.1f, PlayRate);
	}
}

void ABlackKnight::Die()
{
	// ignore if already dead
	if (bIsDead)
	{
		return;
	}

	// raise the dead flag
	bIsDead = true;

	// cancel any attack in progress
	FTimerManager& TimerManager = GetWorld()->GetTimerManager();
	TimerManager.ClearTimer(TelegraphTimer);
	TimerManager.ClearTimer(StrikeTimer);
	TimerManager.ClearTimer(RecoverTimer);

	TelegraphLight->SetVisibility(false);

	// grant the death tag to the character
	Tags.Add(DeathTag);

	// call the delegate
	OnKnightDeath.Broadcast();

	// increment the team score
	if (AShooterGameMode* GM = Cast<AShooterGameMode>(GetWorld()->GetAuthGameMode()))
	{
		GM->IncrementTeamScore(TeamByte);
	}

	// disable capsule collision
	GetCapsuleComponent()->SetCollisionEnabled(ECollisionEnabled::NoCollision);

	// stop movement
	GetCharacterMovement()->StopMovementImmediately();
	GetCharacterMovement()->StopActiveMovement();

	// enable ragdoll physics on the mesh
	GetMesh()->SetCollisionProfileName(RagdollCollisionProfile);
	GetMesh()->SetSimulatePhysics(true);
	GetMesh()->SetPhysicsBlendWeight(1.0f);

	// schedule actor destruction
	TimerManager.SetTimer(DeathTimer, this, &ABlackKnight::DeferredDestruction, DeferredDestructionTime, false);

	UE_LOG(LogUltimateSoulsAdvance, Log, TEXT("%s: died"), *GetName());
}

void ABlackKnight::DeferredDestruction()
{
	Destroy();
}
