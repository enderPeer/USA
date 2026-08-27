// Copyright Epic Games, Inc. All Rights Reserved.


#include "ShooterCameraShakes.h"
#include "Shakes/PerlinNoiseCameraShakePattern.h"

UShooterFireCameraShake::UShooterFireCameraShake(const FObjectInitializer& ObjectInitializer)
	: Super(ObjectInitializer)
{
	// UDefaultCameraShakeBase creates a perlin noise root pattern; configure it as a short firing kick
	if (UPerlinNoiseCameraShakePattern* Pattern = Cast<UPerlinNoiseCameraShakePattern>(GetRootShakePattern()))
	{
		Pattern->Duration = 0.12f;
		Pattern->BlendInTime = 0.02f;
		Pattern->BlendOutTime = 0.08f;

		// rotational kick
		Pattern->Pitch.Amplitude = 0.35f;
		Pattern->Pitch.Frequency = 22.0f;
		Pattern->Yaw.Amplitude = 0.25f;
		Pattern->Yaw.Frequency = 18.0f;
		Pattern->Roll.Amplitude = 0.1f;
		Pattern->Roll.Frequency = 15.0f;

		// slight punch back along the view axis
		Pattern->X.Amplitude = 1.5f;
		Pattern->X.Frequency = 12.0f;

		// tiny FOV punch
		Pattern->FOV.Amplitude = 0.5f;
		Pattern->FOV.Frequency = 20.0f;
	}
}
