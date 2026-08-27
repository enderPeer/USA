// Copyright Epic Games, Inc. All Rights Reserved.


#include "Variant_Shooter/TeleporterPad.h"
#include "Components/CapsuleComponent.h"
#include "Components/PointLightComponent.h"
#include "Components/SceneComponent.h"
#include "Components/SphereComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "Engine/World.h"
#include "GameFramework/Character.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "GameFramework/PlayerController.h"
#include "Materials/MaterialInterface.h"
#include "TimerManager.h"
#include "UObject/ConstructorHelpers.h"
#include "UltimateSoulsAdvance.h"

/** World times at which characters were last teleported, shared by all pads so chained pads can't re-trigger */
static TMap<TWeakObjectPtr<AActor>, double> RecentlyTeleported;

/** Age in seconds past which a cooldown entry is considered stale and pruned */
static constexpr double TeleportEntryStaleAge = 5.0;

ATeleporterPad::ATeleporterPad()
{
	PrimaryActorTick.bCanEverTick = false;

	// create the root
	RootComponent = CreateDefaultSubobject<USceneComponent>(TEXT("Root"));

	// create the pad mesh
	PadMesh = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("Pad Mesh"));
	PadMesh->SetupAttachment(RootComponent);

	PadMesh->SetCollisionProfileName(FName("NoCollision"));
	PadMesh->SetRelativeLocation(FVector(0.0f, 0.0f, 5.0f));
	PadMesh->SetRelativeScale3D(FVector(2.6f, 2.6f, 0.1f));

	static ConstructorHelpers::FObjectFinder<UStaticMesh> CubeMesh(TEXT("/Engine/BasicShapes/Cube.Cube"));
	if (CubeMesh.Object)
	{
		PadMesh->SetStaticMesh(CubeMesh.Object);
	}

	static ConstructorHelpers::FObjectFinder<UMaterialInterface> PadMaterial(TEXT("/Game/LevelPrototyping/Interactable/JumpPad/Assets/Materials/M_GradientGlow.M_GradientGlow"));
	if (PadMaterial.Object)
	{
		PadMesh->SetMaterial(0, PadMaterial.Object);
	}

	// create the glow light
	PadLight = CreateDefaultSubobject<UPointLightComponent>(TEXT("Pad Light"));
	PadLight->SetupAttachment(RootComponent);

	PadLight->SetRelativeLocation(FVector(0.0f, 0.0f, 80.0f));
	PadLight->SetIntensity(5000.0f);
	PadLight->SetAttenuationRadius(400.0f);
	PadLight->SetLightColor(FLinearColor(0.2f, 0.8f, 1.0f));
	PadLight->SetCastShadows(false);

	// create the walk-in trigger sphere
	TriggerSphere = CreateDefaultSubobject<USphereComponent>(TEXT("Trigger Sphere"));
	TriggerSphere->SetupAttachment(RootComponent);

	TriggerSphere->SetRelativeLocation(FVector(0.0f, 0.0f, 90.0f));
	TriggerSphere->SetSphereRadius(140.0f);
	TriggerSphere->SetCollisionEnabled(ECollisionEnabled::QueryOnly);
	TriggerSphere->SetCollisionObjectType(ECC_WorldStatic);
	TriggerSphere->SetCollisionResponseToAllChannels(ECR_Ignore);
	TriggerSphere->SetCollisionResponseToChannel(ECC_Pawn, ECR_Overlap);

	// subscribe to the collision overlap on the sphere
	TriggerSphere->OnComponentBeginOverlap.AddDynamic(this, &ATeleporterPad::OnOverlap);
}

void ATeleporterPad::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	Super::EndPlay(EndPlayReason);

	// clear the retry timer
	GetWorld()->GetTimerManager().ClearTimer(RetryTimer);
}

void ATeleporterPad::OnOverlap(UPrimitiveComponent* OverlappedComponent, AActor* OtherActor, UPrimitiveComponent* OtherComp, int32 OtherBodyIndex, bool bFromSweep, const FHitResult& SweepResult)
{
	// only player-controlled characters may use the pad
	ACharacter* OverlappingCharacter = Cast<ACharacter>(OtherActor);
	if (!OverlappingCharacter || !Cast<APlayerController>(OverlappingCharacter->GetController()))
	{
		return;
	}

	AttemptTeleport(OverlappingCharacter);
}

void ATeleporterPad::AttemptTeleport(ACharacter* Character)
{
	// an unset destination means the pad was placed but never configured
	if (TargetLocation.IsNearlyZero())
	{
		if (!bWarnedNotConfigured)
		{
			bWarnedNotConfigured = true;
			UE_LOG(LogUltimateSoulsAdvance, Warning, TEXT("%s: teleporter pad not configured"), *GetName());
		}
		return;
	}

	const double Now = GetWorld()->GetTimeSeconds();

	// prune stale and invalid cooldown entries
	const double StaleAge = FMath::Max(TeleportEntryStaleAge, (double)RetriggerCooldown);
	for (auto It = RecentlyTeleported.CreateIterator(); It; ++It)
	{
		if (!It.Key().IsValid() || Now - It.Value() > StaleAge)
		{
			It.RemoveCurrent();
		}
	}

	// ignore characters any pad teleported inside the cooldown window
	if (const double* LastTime = RecentlyTeleported.Find(Character))
	{
		if (Now - *LastTime < RetriggerCooldown)
		{
			return;
		}
	}

	// halt all movement so no stale velocity carries over to the destination
	Character->GetCharacterMovement()->StopMovementImmediately();

	// raise the ground-point destination so the capsule center lands clear of the floor
	const FVector Destination = TargetLocation + FVector(0.0f, 0.0f, Character->GetCapsuleComponent()->GetScaledCapsuleHalfHeight() + 2.0f);

	// move the character to the destination
	const FRotator TargetRotation(0.0f, TargetYaw, 0.0f);
	if (!Character->TeleportTo(Destination, TargetRotation, false, false))
	{
		UE_LOG(LogUltimateSoulsAdvance, Warning, TEXT("%s: failed to teleport %s to %s"), *GetName(), *Character->GetName(), *Destination.ToString());

		// try again shortly. Begin overlap only fires once, so the character would otherwise be stranded
		GetWorld()->GetTimerManager().SetTimer(RetryTimer, this, &ATeleporterPad::RetryTeleport, 0.5f, false);
		return;
	}

	// start the cooldown for this character on every pad
	RecentlyTeleported.Add(Character, Now);

	// face the destination yaw. The first person camera follows control rotation
	if (APlayerController* PC = Cast<APlayerController>(Character->GetController()))
	{
		PC->SetControlRotation(TargetRotation);
	}

	UE_LOG(LogUltimateSoulsAdvance, Log, TEXT("%s: teleported %s to %s"), *GetName(), *Character->GetName(), *Destination.ToString());
}

void ATeleporterPad::RetryTeleport()
{
	// re-attempt the teleport for every player character still inside the trigger
	TArray<AActor*> OverlappingActors;
	TriggerSphere->GetOverlappingActors(OverlappingActors, ACharacter::StaticClass());

	for (AActor* OverlappingActor : OverlappingActors)
	{
		ACharacter* OverlappingCharacter = Cast<ACharacter>(OverlappingActor);
		if (OverlappingCharacter && Cast<APlayerController>(OverlappingCharacter->GetController()))
		{
			AttemptTeleport(OverlappingCharacter);
		}
	}
}
