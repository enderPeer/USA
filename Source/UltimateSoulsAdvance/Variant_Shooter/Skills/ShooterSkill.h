// Copyright Epic Games, Inc. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "ShooterSkill.generated.h"

class APawn;
class UAnimSequenceBase;
class UDamageType;

/**
 *  Base class for castable skills in a first person shooter game
 *  Casters read cost, cast time and animation from the class default object,
 *  then spawn the skill actor once the cast completes
 */
UCLASS(abstract)
class ULTIMATESOULSADVANCE_API AShooterSkill : public AActor
{
	GENERATED_BODY()

public:

	/** Display name for this skill */
	UPROPERTY(EditDefaultsOnly, Category="Skill")
	FText SkillName;

	/** Mana consumed when the cast completes */
	UPROPERTY(EditDefaultsOnly, Category="Skill", meta = (ClampMin = 0))
	float ManaCost = 25.0f;

	/** Time the caster spends casting before this skill spawns */
	UPROPERTY(EditDefaultsOnly, Category="Skill", meta = (ClampMin = 0.1, ClampMax = 10, Units = "s"))
	float CastTime = 1.0f;

	/** Animation to play on the caster's first person arms while casting */
	UPROPERTY(EditDefaultsOnly, Category="Skill")
	UAnimSequenceBase* CastAnim = nullptr;

	/** Damage to apply to affected characters */
	UPROPERTY(EditDefaultsOnly, Category="Damage", meta = (ClampMin = 0))
	float Damage = 20.0f;

	/** Type of damage to apply. Can be used to represent specific types of damage such as fire, explosion, etc. */
	UPROPERTY(EditDefaultsOnly, Category="Damage")
	TSubclassOf<UDamageType> DamageType;

	/** Physics impulse to apply to simulating objects in range */
	UPROPERTY(EditDefaultsOnly, Category="Damage", meta = (ClampMin = 0))
	float PhysicsForce = 30000.0f;

public:

	/** Constructor */
	AShooterSkill();

	/** Calculates the world transform this skill should spawn with for the given caster */
	virtual FTransform ComputeSpawnTransform(APawn* Caster) const;

protected:

	/** Looks up actors within the given radius, damages characters and pushes simulating physics objects away from the center.
	 *  Actors already in the optional set are skipped; newly affected actors are added to it */
	void DamageCharactersInRadius(const FVector& Center, float Radius, float DamageAmount, TSet<AActor*>* AlreadyDamaged = nullptr);
};
