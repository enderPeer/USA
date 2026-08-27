// Copyright Epic Games, Inc. All Rights Reserved.


#include "Variant_Shooter/Enemies/BlackKnightController.h"
#include "Navigation/PathFollowingComponent.h"
#include "Variant_Shooter/Enemies/BlackKnight.h"

void ABlackKnightController::OnPossess(APawn* InPawn)
{
	Super::OnPossess(InPawn);

	// ensure we're possessing a knight
	if (ABlackKnight* Knight = Cast<ABlackKnight>(InPawn))
	{
		// add the team tag to the pawn
		Knight->Tags.Add(TeamTag);

		// subscribe to the pawn's death delegate
		Knight->OnKnightDeath.AddDynamic(this, &ABlackKnightController::OnKnightDied);
	}
}

void ABlackKnightController::OnKnightDied()
{
	// stop movement
	if (UPathFollowingComponent* PathFollowing = GetPathFollowingComponent())
	{
		PathFollowing->AbortMove(*this, FPathFollowingResultFlags::UserAbort);
	}

	// unpossess the pawn
	UnPossess();

	// destroy this controller
	Destroy();
}
