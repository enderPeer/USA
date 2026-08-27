// Copyright Epic Games, Inc. All Rights Reserved.


#include "ShooterSkill_FireTornado.h"
#include "Animation/AnimSequenceBase.h"
#include "Components/PointLightComponent.h"
#include "Components/SceneComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "Engine/World.h"
#include "GameFramework/ProjectileMovementComponent.h"
#include "GameFramework/RotatingMovementComponent.h"
#include "Materials/MaterialInterface.h"
#include "TimerManager.h"
#include "UObject/ConstructorHelpers.h"

AShooterSkill_FireTornado::AShooterSkill_FireTornado()
{
	// create the root
	RootComponent = CreateDefaultSubobject<USceneComponent>(TEXT("Root"));

	// create the funnel mesh, flipped tip-down and raised so the wide end faces up
	FunnelMesh = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("Funnel Mesh"));
	FunnelMesh->SetupAttachment(RootComponent);

	FunnelMesh->SetCollisionProfileName(FName("NoCollision"));
	FunnelMesh->SetRelativeRotation(FRotator(180.0f, 0.0f, 0.0f));
	FunnelMesh->SetRelativeLocation(FVector(0.0f, 0.0f, 225.0f));
	FunnelMesh->SetRelativeScale3D(FVector(2.2f, 2.2f, 4.5f));

	static ConstructorHelpers::FObjectFinder<UStaticMesh> ConeMesh(TEXT("/Engine/BasicShapes/Cone.Cone"));
	if (ConeMesh.Object)
	{
		FunnelMesh->SetStaticMesh(ConeMesh.Object);
	}

	static ConstructorHelpers::FObjectFinder<UMaterialInterface> FunnelMaterial(TEXT("/Game/LevelPrototyping/Interactable/JumpPad/Assets/Materials/M_GradientGlow.M_GradientGlow"));
	if (FunnelMaterial.Object)
	{
		FunnelMesh->SetMaterial(0, FunnelMaterial.Object);
	}

	// create the rotating movement that spins the tornado
	RotatingMovement = CreateDefaultSubobject<URotatingMovementComponent>(TEXT("Rotating Movement"));
	RotatingMovement->RotationRate = FRotator(0.0f, 540.0f, 0.0f);

	// create the glow light, positioned mid-funnel
	GlowLight = CreateDefaultSubobject<UPointLightComponent>(TEXT("Glow Light"));
	GlowLight->SetupAttachment(RootComponent);

	GlowLight->SetRelativeLocation(FVector(0.0f, 0.0f, 225.0f));
	GlowLight->SetIntensity(8000.0f);
	GlowLight->SetAttenuationRadius(600.0f);
	GlowLight->SetLightColor(FLinearColor(1.0f, 0.45f, 0.1f));
	GlowLight->SetCastShadows(false);

	// create the projectile movement that drives the tornado forward. No need to attach it because it's not a Scene Component
	ProjectileMovement = CreateDefaultSubobject<UProjectileMovementComponent>(TEXT("Projectile Movement"));

	ProjectileMovement->InitialSpeed = TravelSpeed;
	ProjectileMovement->MaxSpeed = TravelSpeed;
	ProjectileMovement->ProjectileGravityScale = 0.0f;
	ProjectileMovement->bRotationFollowsVelocity = false;

	// skill defaults
	SkillName = NSLOCTEXT("ShooterSkills", "FireTornadoName", "Fire Tornado");
	ManaCost = 35.0f;
	CastTime = 1.2f;
	Damage = 12.0f;

	static ConstructorHelpers::FObjectFinder<UAnimSequenceBase> CastAnimFinder(TEXT("/Game/Characters/Mannequins/Anims/Unarmed/Attack/MM_ChargedAttack.MM_ChargedAttack"));
	if (CastAnimFinder.Object)
	{
		CastAnim = CastAnimFinder.Object;
	}
}

void AShooterSkill_FireTornado::BeginPlay()
{
	Super::BeginPlay();

	// expire after the configured lifetime
	SetLifeSpan(Duration);

	// drive the tornado forward
	ProjectileMovement->MaxSpeed = TravelSpeed;
	ProjectileMovement->Velocity = GetActorForwardVector() * TravelSpeed;

	// start the periodic damage check
	GetWorld()->GetTimerManager().SetTimer(DamageTimer, this, &AShooterSkill_FireTornado::DamageTick, DamagePeriod, true);
}

void AShooterSkill_FireTornado::EndPlay(EEndPlayReason::Type EndPlayReason)
{
	Super::EndPlay(EndPlayReason);

	// clear the damage timer
	GetWorld()->GetTimerManager().ClearTimer(DamageTimer);
}

void AShooterSkill_FireTornado::DamageTick()
{
	// characters that stay in range are deliberately damaged again on every check
	DamageCharactersInRadius(GetActorLocation(), DamageRadius, Damage);

	// make noise so the AI perception system can hear the tornado
	if (GetInstigator())
	{
		MakeNoise(1.0f, GetInstigator(), GetActorLocation());
	}
}
