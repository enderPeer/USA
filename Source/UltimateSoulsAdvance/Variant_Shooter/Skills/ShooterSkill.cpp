// Copyright Epic Games, Inc. All Rights Reserved.


#include "ShooterSkill.h"
#include "Components/CapsuleComponent.h"
#include "Components/PrimitiveComponent.h"
#include "Engine/OverlapResult.h"
#include "Engine/World.h"
#include "GameFramework/Character.h"
#include "GameFramework/Controller.h"
#include "GameFramework/DamageType.h"
#include "GameFramework/Pawn.h"
#include "Kismet/GameplayStatics.h"

AShooterSkill::AShooterSkill()
{
	PrimaryActorTick.bCanEverTick = false;

	// set the default damage type
	DamageType = UDamageType::StaticClass();
}

FTransform AShooterSkill::ComputeSpawnTransform(APawn* Caster) const
{
	// place the skill ahead of the caster at their yaw
	const FRotator YawRotation(0.0f, Caster->GetActorRotation().Yaw, 0.0f);

	FVector SpawnLocation = Caster->GetActorLocation() + (YawRotation.Vector() * 150.0f);

	// characters pivot at the capsule center, so drop the skill to ground level
	if (const ACharacter* CasterCharacter = Cast<ACharacter>(Caster))
	{
		SpawnLocation.Z -= CasterCharacter->GetCapsuleComponent()->GetScaledCapsuleHalfHeight() - 20.0f;
	}

	return FTransform(YawRotation, SpawnLocation);
}

void AShooterSkill::DamageCharactersInRadius(const FVector& Center, float Radius, float DamageAmount, TSet<AActor*>* AlreadyDamaged)
{
	// do a sphere overlap check to look for nearby actors to damage
	TArray<FOverlapResult> Overlaps;

	FCollisionShape OverlapShape;
	OverlapShape.SetSphere(Radius);

	FCollisionObjectQueryParams ObjectParams;
	ObjectParams.AddObjectTypesToQuery(ECC_Pawn);
	ObjectParams.AddObjectTypesToQuery(ECC_WorldDynamic);
	ObjectParams.AddObjectTypesToQuery(ECC_PhysicsBody);

	FCollisionQueryParams QueryParams;
	QueryParams.AddIgnoredActor(this);
	QueryParams.AddIgnoredActor(GetOwner());
	QueryParams.AddIgnoredActor(GetInstigator());

	GetWorld()->OverlapMultiByObjectType(Overlaps, Center, FQuat::Identity, ObjectParams, OverlapShape, QueryParams);

	// the caster may already be gone, so guard the instigator before dereferencing
	AController* InstigatorController = GetInstigator() ? GetInstigator()->GetController() : nullptr;

	// overlaps may return the same actor multiple times per each component overlapped
	// ensure we only damage each actor once by adding it to a damaged set
	TSet<AActor*> LocalDamaged;
	TSet<AActor*>& DamagedActors = AlreadyDamaged ? *AlreadyDamaged : LocalDamaged;

	// process the overlap results
	for (const FOverlapResult& CurrentOverlap : Overlaps)
	{
		AActor* OverlapActor = CurrentOverlap.GetActor();

		if (!OverlapActor || DamagedActors.Contains(OverlapActor))
		{
			continue;
		}

		// have we found a character?
		ACharacter* HitCharacter = Cast<ACharacter>(OverlapActor);

		if (HitCharacter)
		{
			// skip characters behind blocking geometry, leaving them out of the damaged set
			// so a later check with line of sight can still affect them
			FCollisionQueryParams OcclusionParams;
			OcclusionParams.AddIgnoredActor(this);
			OcclusionParams.AddIgnoredActor(GetOwner());
			OcclusionParams.AddIgnoredActor(GetInstigator());
			OcclusionParams.AddIgnoredActor(HitCharacter);

			FHitResult OcclusionHit;

			if (GetWorld()->LineTraceSingleByChannel(OcclusionHit, Center, HitCharacter->GetActorLocation(), ECC_Visibility, OcclusionParams))
			{
				continue;
			}
		}

		DamagedActors.Add(OverlapActor);

		if (HitCharacter)
		{
			// apply damage to the character
			UGameplayStatics::ApplyDamage(HitCharacter, DamageAmount, InstigatorController, this, DamageType);
		}

		// push simulating physics objects away from the center
		if (UPrimitiveComponent* RootPrimitive = Cast<UPrimitiveComponent>(OverlapActor->GetRootComponent()))
		{
			if (RootPrimitive->IsSimulatingPhysics())
			{
				const FVector PushDirection = (OverlapActor->GetActorLocation() - Center).GetSafeNormal();

				RootPrimitive->AddImpulseAtLocation(PushDirection * PhysicsForce, OverlapActor->GetActorLocation());
			}
		}
	}
}
