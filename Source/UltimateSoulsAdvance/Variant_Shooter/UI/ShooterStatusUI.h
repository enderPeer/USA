// Copyright Epic Games, Inc. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "ShooterStatusUI.generated.h"

class UBorder;
class UCanvasPanel;
class UHorizontalBox;
class UProgressBar;
class UTextBlock;
class UVerticalBox;

/**
 *  Status HUD widget for a first person shooter game
 *  Builds its widget tree in C++ and polls the owning ShooterCharacter every frame
 *  Shows the health bar, mana bar, cast bar and skill hotkey slots
 */
UCLASS()
class ULTIMATESOULSADVANCE_API UShooterStatusUI : public UUserWidget
{
	GENERATED_BODY()

protected:

	/** Number of skill slot cells to build */
	static constexpr int32 NumSkillCells = 9;

	/** Root canvas holding the HUD panels */
	UPROPERTY()
	TObjectPtr<UCanvasPanel> RootCanvas;

	/** Health bar */
	UPROPERTY()
	TObjectPtr<UProgressBar> HealthBar;

	/** Health value text */
	UPROPERTY()
	TObjectPtr<UTextBlock> HealthText;

	/** Mana bar */
	UPROPERTY()
	TObjectPtr<UProgressBar> ManaBar;

	/** Mana value text */
	UPROPERTY()
	TObjectPtr<UTextBlock> ManaText;

	/** Cast bar container, collapsed while no cast is in progress */
	UPROPERTY()
	TObjectPtr<UVerticalBox> CastBarPanel;

	/** Casting skill name text */
	UPROPERTY()
	TObjectPtr<UTextBlock> CastText;

	/** Cast progress bar */
	UPROPERTY()
	TObjectPtr<UProgressBar> CastBar;

	/** Border cell for each skill slot */
	UPROPERTY()
	TArray<TObjectPtr<UBorder>> SkillCellBorders;

	/** Hotkey number text for each skill slot */
	UPROPERTY()
	TArray<TObjectPtr<UTextBlock>> SkillCellNumbers;

	/** Skill name text for each skill slot */
	UPROPERTY()
	TArray<TObjectPtr<UTextBlock>> SkillCellNames;

public:

	/** Builds the widget tree */
	virtual bool Initialize() override;

protected:

	/** Polls the owning character and refreshes the HUD */
	virtual void NativeTick(const FGeometry& MyGeometry, float InDeltaTime) override;

	/** Builds one labeled status bar row and appends it to the container */
	UProgressBar* BuildStatusBarRow(UVerticalBox* Container, const FText& Label, const FLinearColor& BarColor, TObjectPtr<UTextBlock>& OutValueText);

	/** Builds one skill slot cell and appends it to the container */
	void BuildSkillCell(UHorizontalBox* Container, int32 CellIndex);
};
