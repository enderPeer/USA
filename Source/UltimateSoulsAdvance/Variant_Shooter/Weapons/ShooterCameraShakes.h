// Copyright Epic Games, Inc. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "Shakes/DefaultCameraShakeBase.h"
#include "ShooterCameraShakes.generated.h"

/**
 *  Short perlin-noise camera kick played once per shot fired
 */
UCLASS()
class ULTIMATESOULSADVANCE_API UShooterFireCameraShake : public UDefaultCameraShakeBase
{
	GENERATED_BODY()

public:

	/** Constructor */
	UShooterFireCameraShake(const FObjectInitializer& ObjectInitializer);
};
