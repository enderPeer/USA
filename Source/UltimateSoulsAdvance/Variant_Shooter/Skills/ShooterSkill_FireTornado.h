// Copyright Epic Games, Inc. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "ShooterSkill.h"
#include "ShooterSkill_FireTornado.generated.h"

class UPointLightComponent;
class UProjectileMovementComponent;
class URotatingMovementComponent;
class UStaticMeshComponent;

/**
 *  A fire tornado skill actor
 *  Travels forward from the caster while spinning,
 *  periodically damaging every character caught in its radius until it expires
 */
UCLASS()
class ULTIMATESOULSADVANCE_API AShooterSkill_FireTornado : public AShooterSkill
{
	GENERATED_BODY()

	/** Spinning funnel mesh */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Components", meta = (AllowPrivateAccess = "true"))
	UStaticMeshComponent* FunnelMesh;

	/** Spins the tornado */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Components", meta = (AllowPrivateAccess = "true"))
	URotatingMovementComponent* RotatingMovement;

	/** Fiery glow light */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Components", meta = (AllowPrivateAccess = "true"))
	UPointLightComponent* GlowLight;

	/** Drives the tornado forward */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Components", meta = (AllowPrivateAccess = "true"))
	UProjectileMovementComponent* ProjectileMovement;

protected:

	/** Forward travel speed of the tornado */
	UPROPERTY(EditDefaultsOnly, Category="Tornado", meta = (ClampMin = 0))
	float TravelSpeed = 350.0f;

	/** Radius of the periodic damage check */
	UPROPERTY(EditDefaultsOnly, Category="Tornado", meta = (ClampMin = 0, Units = "cm"))
	float DamageRadius = 180.0f;

	/** Time between damage checks */
	UPROPERTY(EditDefaultsOnly, Category="Tornado", meta = (ClampMin = 0.1, Units = "s"))
	float DamagePeriod = 0.5f;

	/** How long the tornado lasts before expiring */
	UPROPERTY(EditDefaultsOnly, Category="Tornado", meta = (ClampMin = 0.1, Units = "s"))
	float Duration = 6.0f;

	/** Timer for the periodic damage check */
	FTimerHandle DamageTimer;

public:

	/** Constructor */
	AShooterSkill_FireTornado();

protected:

	/** Gameplay initialization */
	virtual void BeginPlay() override;

	/** Gameplay cleanup */
	virtual void EndPlay(EEndPlayReason::Type EndPlayReason) override;

	/** Called from the damage timer to damage every character in range */
	void DamageTick();
};
