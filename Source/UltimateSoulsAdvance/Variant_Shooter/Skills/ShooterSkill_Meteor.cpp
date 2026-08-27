// Copyright Epic Games, Inc. All Rights Reserved.


#include "ShooterSkill_Meteor.h"
#include "Animation/AnimSequenceBase.h"
#include "Components/PointLightComponent.h"
#include "Components/SphereComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "Engine/World.h"
#include "GameFramework/Pawn.h"
#include "GameFramework/ProjectileMovementComponent.h"
#include "Materials/MaterialInterface.h"
#include "UObject/ConstructorHelpers.h"

AShooterSkill_Meteor::AShooterSkill_Meteor()
{
	// create the collision component and assign it as the root
	RootComponent = CollisionComponent = CreateDefaultSubobject<USphereComponent>(TEXT("Collision Component"));

	CollisionComponent->SetSphereRadius(60.0f);
	CollisionComponent->SetCollisionEnabled(ECollisionEnabled::QueryAndPhysics);
	CollisionComponent->SetCollisionResponseToAllChannels(ECR_Block);
	CollisionComponent->CanCharacterStepUpOn = ECanBeCharacterBase::ECB_No;

	// create the rock mesh
	RockMesh = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("Rock Mesh"));
	RockMesh->SetupAttachment(RootComponent);

	RockMesh->SetCollisionProfileName(FName("NoCollision"));
	RockMesh->SetRelativeScale3D(FVector(1.6f));

	static ConstructorHelpers::FObjectFinder<UStaticMesh> SphereMesh(TEXT("/Engine/BasicShapes/Sphere.Sphere"));
	if (SphereMesh.Object)
	{
		RockMesh->SetStaticMesh(SphereMesh.Object);
	}

	static ConstructorHelpers::FObjectFinder<UMaterialInterface> RockMaterial(TEXT("/Game/LevelPrototyping/Interactable/JumpPad/Assets/Materials/M_GradientGlow.M_GradientGlow"));
	if (RockMaterial.Object)
	{
		RockMesh->SetMaterial(0, RockMaterial.Object);
	}

	// create the glow light
	GlowLight = CreateDefaultSubobject<UPointLightComponent>(TEXT("Glow Light"));
	GlowLight->SetupAttachment(RootComponent);

	GlowLight->SetIntensity(20000.0f);
	GlowLight->SetAttenuationRadius(800.0f);
	GlowLight->SetLightColor(FLinearColor(1.0f, 0.45f, 0.1f));
	GlowLight->SetCastShadows(false);

	// create the projectile movement that drives the fall. No need to attach it because it's not a Scene Component
	ProjectileMovement = CreateDefaultSubobject<UProjectileMovementComponent>(TEXT("Projectile Movement"));

	ProjectileMovement->InitialSpeed = FallSpeed;
	ProjectileMovement->MaxSpeed = FallSpeed;
	ProjectileMovement->ProjectileGravityScale = 1.5f;
	ProjectileMovement->bShouldBounce = false;

	// skill defaults
	SkillName = NSLOCTEXT("ShooterSkills", "MeteorName", "Meteor");
	ManaCost = 50.0f;
	CastTime = 2.0f;
	Damage = 65.0f;

	static ConstructorHelpers::FObjectFinder<UAnimSequenceBase> CastAnimFinder(TEXT("/Game/Characters/Mannequins/Anims/Unarmed/Attack/MM_Attack_01.MM_Attack_01"));
	if (CastAnimFinder.Object)
	{
		CastAnim = CastAnimFinder.Object;
	}
}

FTransform AShooterSkill_Meteor::ComputeSpawnTransform(APawn* Caster) const
{
	// find the point the caster is aiming at.
	// this runs on the class default object, so the world must come from the caster
	FVector ViewLocation;
	FRotator ViewRotation;
	Caster->GetActorEyesViewPoint(ViewLocation, ViewRotation);

	const FVector TraceEnd = ViewLocation + (ViewRotation.Vector() * TargetRange);

	FHitResult OutHit;

	FCollisionQueryParams QueryParams;
	QueryParams.AddIgnoredActor(Caster);

	Caster->GetWorld()->LineTraceSingleByChannel(OutHit, ViewLocation, TraceEnd, ECC_Visibility, QueryParams);

	// target either the impact point or the trace end
	const FVector TargetLocation = OutHit.bBlockingHit ? OutHit.ImpactPoint : OutHit.TraceEnd;

	// spawn high above the target so the meteor falls onto it,
	// checking for ceilings so it doesn't spawn inside a roof and detonate there
	float ClampedSpawnHeight = SpawnHeight;

	FHitResult CeilingHit;

	// nudge the trace start up a little so it doesn't immediately hit the ground at the target
	const FVector UpTraceStart = TargetLocation + FVector(0.0f, 0.0f, 5.0f);
	const FVector UpTraceEnd = TargetLocation + FVector(0.0f, 0.0f, SpawnHeight);

	if (Caster->GetWorld()->LineTraceSingleByChannel(CeilingHit, UpTraceStart, UpTraceEnd, ECC_Visibility, QueryParams))
	{
		// clamp the spawn just below the ceiling, keeping enough clearance above the target to fall
		const float SphereRadius = CollisionComponent->GetScaledSphereRadius();

		ClampedSpawnHeight = FMath::Max(CeilingHit.ImpactPoint.Z - TargetLocation.Z - SphereRadius - 10.0f, SphereRadius * 1.5f);
	}

	return FTransform(FRotator::ZeroRotator, TargetLocation + FVector(0.0f, 0.0f, ClampedSpawnHeight));
}

void AShooterSkill_Meteor::BeginPlay()
{
	Super::BeginPlay();

	// ignore the pawn that cast this meteor
	if (GetInstigator())
	{
		CollisionComponent->IgnoreActorWhenMoving(GetInstigator(), true);
	}

	// fall straight down
	ProjectileMovement->MaxSpeed = FallSpeed;
	ProjectileMovement->Velocity = FVector(0.0f, 0.0f, -FallSpeed);
}

void AShooterSkill_Meteor::NotifyHit(class UPrimitiveComponent* MyComp, AActor* Other, UPrimitiveComponent* OtherComp, bool bSelfMoved, FVector HitLocation, FVector HitNormal, FVector NormalImpulse, const FHitResult& Hit)
{
	Super::NotifyHit(MyComp, Other, OtherComp, bSelfMoved, HitLocation, HitNormal, NormalImpulse, Hit);

	// ignore if we've already impacted
	if (bImpacted)
	{
		return;
	}

	bImpacted = true;

	// apply impact damage centered on the meteor
	DamageCharactersInRadius(GetActorLocation(), ImpactRadius, Damage, &DamagedActors);

	// make a loud noise so the AI perception system can hear the impact
	if (GetInstigator())
	{
		MakeNoise(3.0f, GetInstigator(), GetActorLocation());
	}

	// hide the rock and stop moving; the glow light lingers briefly
	RockMesh->SetHiddenInGame(true);
	SetActorEnableCollision(false);

	ProjectileMovement->StopMovementImmediately();
	ProjectileMovement->Deactivate();

	SetLifeSpan(0.4f);
}
