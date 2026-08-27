// Copyright Epic Games, Inc. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "TeleporterPad.generated.h"

class UStaticMeshComponent;
class UPointLightComponent;
class USphereComponent;
class UPrimitiveComponent;
class ACharacter;

/**
 *  A walk-in teleporter pad.
 *  Sends overlapping player characters to a preset destination in the level.
 */
UCLASS()
class ULTIMATESOULSADVANCE_API ATeleporterPad : public AActor
{
	GENERATED_BODY()

	/** Flat glowing pad mesh */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Components", meta = (AllowPrivateAccess = "true"))
	UStaticMeshComponent* PadMesh;

	/** Decorative light hovering over the pad */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Components", meta = (AllowPrivateAccess = "true"))
	UPointLightComponent* PadLight;

	/** Walk-in trigger sphere */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Components", meta = (AllowPrivateAccess = "true"))
	USphereComponent* TriggerSphere;

protected:

	/** Ground point the player is sent to. Characters arrive raised by their capsule half height */
	UPROPERTY(EditAnywhere, Category="Teleport")
	FVector TargetLocation = FVector::ZeroVector;

	/** Control yaw the player faces after teleporting */
	UPROPERTY(EditAnywhere, Category="Teleport", meta = (ClampMin = -180, ClampMax = 180))
	float TargetYaw = 0.0f;

	/** Time to wait before a teleported character may be teleported again, by any pad */
	UPROPERTY(EditAnywhere, Category="Teleport", meta = (ClampMin = 0, Units = "s"))
	float RetriggerCooldown = 1.0f;

	/** Retry timer armed when a teleport attempt fails */
	FTimerHandle RetryTimer;

	/** If true, the unconfigured pad warning has already been logged */
	bool bWarnedNotConfigured = false;

public:

	/** Constructor */
	ATeleporterPad();

protected:

	/** Gameplay cleanup */
	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;

	/** Handles collision overlap */
	UFUNCTION()
	void OnOverlap(UPrimitiveComponent* OverlappedComponent, AActor* OtherActor, UPrimitiveComponent* OtherComp, int32 OtherBodyIndex, bool bFromSweep, const FHitResult& SweepResult);

	/** Attempts to teleport the given character, honoring the shared cooldown. Arms a retry on failure */
	void AttemptTeleport(ACharacter* Character);

	/** Re-runs the teleport attempt for player characters still inside the trigger sphere */
	void RetryTeleport();
};
