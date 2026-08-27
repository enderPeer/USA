// Copyright Epic Games, Inc. All Rights Reserved.


#include "Variant_Shooter/Enemies/BlackKnightSpawner.h"
#include "Components/ArrowComponent.h"
#include "Components/CapsuleComponent.h"
#include "Components/SceneComponent.h"
#include "Engine/World.h"
#include "TimerManager.h"
#include "UltimateSoulsAdvance.h"
#include "Variant_Shooter/Enemies/BlackKnight.h"

ABlackKnightSpawner::ABlackKnightSpawner()
{
	PrimaryActorTick.bCanEverTick = false;

	// default to the native knight
	KnightClass = ABlackKnight::StaticClass();

	// create the root
	RootComponent = CreateDefaultSubobject<USceneComponent>(TEXT("Root"));

	// create the reference spawn capsule
	SpawnCapsule = CreateDefaultSubobject<UCapsuleComponent>(TEXT("Spawn Capsule"));
	SpawnCapsule->SetupAttachment(RootComponent);

	SpawnCapsule->SetRelativeLocation(FVector(0.0f, 0.0f, 90.0f));
	SpawnCapsule->SetCapsuleSize(35.0f, 90.0f);
	SpawnCapsule->SetCollisionProfileName(FName("NoCollision"));

	SpawnDirection = CreateDefaultSubobject<UArrowComponent>(TEXT("Spawn Direction"));
	SpawnDirection->SetupAttachment(RootComponent);
}

void ABlackKnightSpawner::BeginPlay()
{
	Super::BeginPlay();

	// run spawn attempts on a fixed cadence for the lifetime of the spawner
	GetWorld()->GetTimerManager().SetTimer(SpawnTimer, this, &ABlackKnightSpawner::TrySpawnKnight, RespawnDelay, true, InitialSpawnDelay);
}

void ABlackKnightSpawner::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	Super::EndPlay(EndPlayReason);

	// clear the spawn timer
	GetWorld()->GetTimerManager().ClearTimer(SpawnTimer);
}

void ABlackKnightSpawner::TrySpawnKnight()
{
	// drop knights that have died or been destroyed so their slots free up
	SpawnedKnights.RemoveAll([](const TWeakObjectPtr<ABlackKnight>& Knight)
	{
		return !Knight.IsValid() || Knight->IsDead();
	});

	// hold while we're at capacity
	if (SpawnedKnights.Num() >= MaxAlive || !IsValid(KnightClass))
	{
		return;
	}

	// spawn at the reference capsule with a random horizontal offset
	FTransform SpawnTransform = SpawnCapsule->GetComponentTransform();

	const FVector2D Offset = FMath::RandPointInCircle(SpawnSpread);
	SpawnTransform.AddToTranslation(FVector(Offset.X, Offset.Y, 0.0f));

	FActorSpawnParameters SpawnParams;
	SpawnParams.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AdjustIfPossibleButAlwaysSpawn;

	ABlackKnight* SpawnedKnight = GetWorld()->SpawnActor<ABlackKnight>(KnightClass, SpawnTransform, SpawnParams);

	// was the knight successfully created?
	if (SpawnedKnight)
	{
		// take up a spawn slot until the knight dies or is destroyed
		SpawnedKnights.Add(SpawnedKnight);

		UE_LOG(LogUltimateSoulsAdvance, Log, TEXT("%s: spawned %s (%d/%d alive)"), *GetName(), *SpawnedKnight->GetName(), SpawnedKnights.Num(), MaxAlive);
	}
}
