// Copyright Epic Games, Inc. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "ShooterSkill.h"
#include "ShooterSkill_Meteor.generated.h"

class UPointLightComponent;
class UProjectileMovementComponent;
class USphereComponent;
class UStaticMeshComponent;

/**
 *  A falling meteor skill actor
 *  Spawns high above the point the caster is aiming at, falls straight down,
 *  and applies radial damage around its impact point
 */
UCLASS()
class ULTIMATESOULSADVANCE_API AShooterSkill_Meteor : public AShooterSkill
{
	GENERATED_BODY()

	/** Provides collision detection for the falling meteor */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Components", meta = (AllowPrivateAccess = "true"))
	USphereComponent* CollisionComponent;

	/** Glowing rock mesh */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Components", meta = (AllowPrivateAccess = "true"))
	UStaticMeshComponent* RockMesh;

	/** Fiery glow light */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Components", meta = (AllowPrivateAccess = "true"))
	UPointLightComponent* GlowLight;

	/** Drives the meteor's fall */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Components", meta = (AllowPrivateAccess = "true"))
	UProjectileMovementComponent* ProjectileMovement;

protected:

	/** Downward speed of the falling meteor */
	UPROPERTY(EditDefaultsOnly, Category="Meteor", meta = (ClampMin = 0))
	float FallSpeed = 2200.0f;

	/** Max distance of the caster's aim trace used to pick the target point */
	UPROPERTY(EditDefaultsOnly, Category="Meteor", meta = (ClampMin = 0, Units = "cm"))
	float TargetRange = 4000.0f;

	/** Height above the target point the meteor spawns at */
	UPROPERTY(EditDefaultsOnly, Category="Meteor", meta = (ClampMin = 0, Units = "cm"))
	float SpawnHeight = 1500.0f;

	/** Max distance for actors to be affected by impact damage */
	UPROPERTY(EditDefaultsOnly, Category="Meteor", meta = (ClampMin = 0, Units = "cm"))
	float ImpactRadius = 420.0f;

	/** If true, the meteor has already impacted */
	UPROPERTY(Transient)
	bool bImpacted = false;

	/** Actors already damaged by the impact */
	TSet<AActor*> DamagedActors;

public:

	/** Constructor */
	AShooterSkill_Meteor();

	/** Spawns high above the point the caster is aiming at */
	virtual FTransform ComputeSpawnTransform(APawn* Caster) const override;

protected:

	/** Gameplay initialization */
	virtual void BeginPlay() override;

	/** Handles collision */
	virtual void NotifyHit(class UPrimitiveComponent* MyComp, AActor* Other, UPrimitiveComponent* OtherComp, bool bSelfMoved, FVector HitLocation, FVector HitNormal, FVector NormalImpulse, const FHitResult& Hit) override;
};
