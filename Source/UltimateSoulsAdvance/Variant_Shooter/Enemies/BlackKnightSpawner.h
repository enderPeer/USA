// Copyright Epic Games, Inc. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "BlackKnightSpawner.generated.h"

class UCapsuleComponent;
class UArrowComponent;
class ABlackKnight;

/**
 *  An Actor in charge of keeping a number of Black Knights alive.
 *  Runs spawn attempts on a fixed cadence and replaces knights as they die.
 */
UCLASS()
class ULTIMATESOULSADVANCE_API ABlackKnightSpawner : public AActor
{
	GENERATED_BODY()

	/** Reference capsule knights are spawned at */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Components", meta = (AllowPrivateAccess = "true"))
	UCapsuleComponent* SpawnCapsule;

	/** Editor visualization for the spawn facing */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Components", meta = (AllowPrivateAccess = "true"))
	UArrowComponent* SpawnDirection;

protected:

	/** Type of knight to spawn */
	UPROPERTY(EditAnywhere, Category="Spawning")
	TSubclassOf<ABlackKnight> KnightClass;

	/** Maximum number of spawned knights alive at the same time */
	UPROPERTY(EditAnywhere, Category="Spawning", meta = (ClampMin = 0, ClampMax = 10))
	int32 MaxAlive = 2;

	/** Time to wait before the first spawn attempt on game start */
	UPROPERTY(EditAnywhere, Category="Spawning", meta = (ClampMin = 0, Units = "s"))
	float InitialSpawnDelay = 3.0f;

	/** Time between spawn attempts */
	UPROPERTY(EditAnywhere, Category="Spawning", meta = (ClampMin = 0.1, Units = "s"))
	float RespawnDelay = 6.0f;

	/** Radius of the random horizontal offset applied to each spawn so knights don't stack */
	UPROPERTY(EditAnywhere, Category="Spawning", meta = (ClampMin = 0))
	float SpawnSpread = 350.0f;

	/** Knights spawned by this spawner that may still hold a slot. Pruned of dead and destroyed knights on each spawn attempt */
	TArray<TWeakObjectPtr<ABlackKnight>> SpawnedKnights;

	/** Timer driving the spawn attempts */
	FTimerHandle SpawnTimer;

public:

	/** Constructor */
	ABlackKnightSpawner();

protected:

	/** Initialization */
	virtual void BeginPlay() override;

	/** Cleanup */
	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;

	/** Spawns a knight if the alive count allows it */
	void TrySpawnKnight();
};
