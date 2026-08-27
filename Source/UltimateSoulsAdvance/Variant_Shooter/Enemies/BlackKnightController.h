// Copyright Epic Games, Inc. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "AIController.h"
#include "BlackKnightController.generated.h"

/**
 *  Simple AI Controller for the Black Knight melee enemy.
 *  Movement and combat decisions are driven by the possessed pawn itself.
 */
UCLASS()
class ULTIMATESOULSADVANCE_API ABlackKnightController : public AAIController
{
	GENERATED_BODY()

protected:

	/** Team tag for pawn friend or foe identification */
	UPROPERTY(EditAnywhere, Category="Team")
	FName TeamTag = FName("Enemy");

protected:

	/** Pawn initialization */
	virtual void OnPossess(APawn* InPawn) override;

	/** Called when the possessed pawn dies */
	UFUNCTION()
	void OnKnightDied();
};
