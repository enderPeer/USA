// Copyright Epic Games, Inc. All Rights Reserved.


#include "ShooterStatusUI.h"
#include "ShooterCharacter.h"
#include "Skills/ShooterSkill.h"
#include "Blueprint/WidgetTree.h"
#include "Components/Border.h"
#include "Components/CanvasPanel.h"
#include "Components/CanvasPanelSlot.h"
#include "Components/HorizontalBox.h"
#include "Components/HorizontalBoxSlot.h"
#include "Components/ProgressBar.h"
#include "Components/SizeBox.h"
#include "Components/TextBlock.h"
#include "Components/VerticalBox.h"
#include "Components/VerticalBoxSlot.h"
#include "Styling/CoreStyle.h"
#include "UltimateSoulsAdvance.h"

/** Fill color for the health bar */
static const FLinearColor HealthBarFillColor(0.85f, 0.1f, 0.1f);

/** Fill color for the mana bar */
static const FLinearColor ManaBarFillColor(0.15f, 0.4f, 1.0f);

/** Fill color flashed on the mana bar when a mana spend is refused */
static const FLinearColor ManaDeniedFillColor(1.0f, 0.1f, 0.1f);

/** Fill color for the cast bar */
static const FLinearColor CastBarFillColor(1.0f, 0.6f, 0.1f);

/** How long the mana bar flashes after a refused mana spend */
static constexpr float ManaDeniedFlashTime = 0.4f;

bool UShooterStatusUI::Initialize()
{
	if (!Super::Initialize())
	{
		return false;
	}

	if (!WidgetTree)
	{
		return true;
	}

	// native widgets own their tree; only build it once
	if (WidgetTree->RootWidget)
	{
		UE_LOG(LogUltimateSoulsAdvance, Warning, TEXT("%s: native status HUD build skipped, the widget tree already has a root widget"), *GetName());
		return true;
	}

	RootCanvas = WidgetTree->ConstructWidget<UCanvasPanel>();
	WidgetTree->RootWidget = RootCanvas;

	// bottom left: health and mana bars
	UVerticalBox* StatusPanel = WidgetTree->ConstructWidget<UVerticalBox>();

	HealthBar = BuildStatusBarRow(StatusPanel, NSLOCTEXT("ShooterStatus", "HealthLabel", "HP"), HealthBarFillColor, HealthText);
	ManaBar = BuildStatusBarRow(StatusPanel, NSLOCTEXT("ShooterStatus", "ManaLabel", "MP"), ManaBarFillColor, ManaText);

	if (UCanvasPanelSlot* PanelSlot = RootCanvas->AddChildToCanvas(StatusPanel))
	{
		PanelSlot->SetAnchors(FAnchors(0.0f, 1.0f, 0.0f, 1.0f));
		PanelSlot->SetAlignment(FVector2D(0.0f, 1.0f));
		PanelSlot->SetPosition(FVector2D(40.0f, -40.0f));
		PanelSlot->SetAutoSize(true);
	}

	// bottom center: skill hotkey cells
	UHorizontalBox* SkillRow = WidgetTree->ConstructWidget<UHorizontalBox>();

	for (int32 CellIndex = 0; CellIndex < NumSkillCells; ++CellIndex)
	{
		BuildSkillCell(SkillRow, CellIndex);
	}

	if (UCanvasPanelSlot* SkillRowSlot = RootCanvas->AddChildToCanvas(SkillRow))
	{
		SkillRowSlot->SetAnchors(FAnchors(0.5f, 1.0f, 0.5f, 1.0f));
		SkillRowSlot->SetAlignment(FVector2D(0.5f, 1.0f));
		SkillRowSlot->SetPosition(FVector2D(0.0f, -40.0f));
		SkillRowSlot->SetAutoSize(true);
	}

	// above the skill row: cast bar, hidden until a cast starts
	CastBarPanel = WidgetTree->ConstructWidget<UVerticalBox>();

	CastText = WidgetTree->ConstructWidget<UTextBlock>();
	CastText->SetFont(FCoreStyle::GetDefaultFontStyle("Bold", 12));

	if (UVerticalBoxSlot* CastTextSlot = CastBarPanel->AddChildToVerticalBox(CastText))
	{
		CastTextSlot->SetHorizontalAlignment(HAlign_Center);
		CastTextSlot->SetPadding(FMargin(0.0f, 0.0f, 0.0f, 4.0f));
	}

	CastBar = WidgetTree->ConstructWidget<UProgressBar>();
	CastBar->SetFillColorAndOpacity(CastBarFillColor);
	CastBar->SetPercent(0.0f);

	USizeBox* CastBarSize = WidgetTree->ConstructWidget<USizeBox>();
	CastBarSize->SetWidthOverride(300.0f);
	CastBarSize->SetHeightOverride(14.0f);
	CastBarSize->AddChild(CastBar);

	if (UVerticalBoxSlot* CastBarSlot = CastBarPanel->AddChildToVerticalBox(CastBarSize))
	{
		CastBarSlot->SetHorizontalAlignment(HAlign_Center);
	}

	CastBarPanel->SetVisibility(ESlateVisibility::Collapsed);

	if (UCanvasPanelSlot* CastPanelSlot = RootCanvas->AddChildToCanvas(CastBarPanel))
	{
		CastPanelSlot->SetAnchors(FAnchors(0.5f, 1.0f, 0.5f, 1.0f));
		CastPanelSlot->SetAlignment(FVector2D(0.5f, 1.0f));
		CastPanelSlot->SetPosition(FVector2D(0.0f, -140.0f));
		CastPanelSlot->SetAutoSize(true);
	}

	return true;
}

UProgressBar* UShooterStatusUI::BuildStatusBarRow(UVerticalBox* Container, const FText& Label, const FLinearColor& BarColor, TObjectPtr<UTextBlock>& OutValueText)
{
	UHorizontalBox* Row = WidgetTree->ConstructWidget<UHorizontalBox>();

	UTextBlock* LabelText = WidgetTree->ConstructWidget<UTextBlock>();
	LabelText->SetText(Label);
	LabelText->SetFont(FCoreStyle::GetDefaultFontStyle("Bold", 12));
	LabelText->SetMinDesiredWidth(28.0f);

	if (UHorizontalBoxSlot* LabelSlot = Row->AddChildToHorizontalBox(LabelText))
	{
		LabelSlot->SetPadding(FMargin(0.0f, 0.0f, 8.0f, 0.0f));
		LabelSlot->SetVerticalAlignment(VAlign_Center);
	}

	UProgressBar* Bar = WidgetTree->ConstructWidget<UProgressBar>();
	Bar->SetFillColorAndOpacity(BarColor);
	Bar->SetPercent(0.0f);

	USizeBox* BarSize = WidgetTree->ConstructWidget<USizeBox>();
	BarSize->SetWidthOverride(260.0f);
	BarSize->SetHeightOverride(18.0f);
	BarSize->AddChild(Bar);

	if (UHorizontalBoxSlot* BarSlot = Row->AddChildToHorizontalBox(BarSize))
	{
		BarSlot->SetVerticalAlignment(VAlign_Center);
	}

	OutValueText = WidgetTree->ConstructWidget<UTextBlock>();
	OutValueText->SetFont(FCoreStyle::GetDefaultFontStyle("Regular", 12));

	if (UHorizontalBoxSlot* ValueSlot = Row->AddChildToHorizontalBox(OutValueText))
	{
		ValueSlot->SetPadding(FMargin(8.0f, 0.0f, 0.0f, 0.0f));
		ValueSlot->SetVerticalAlignment(VAlign_Center);
	}

	if (UVerticalBoxSlot* RowSlot = Container->AddChildToVerticalBox(Row))
	{
		RowSlot->SetPadding(FMargin(0.0f, 2.0f));
	}

	return Bar;
}

void UShooterStatusUI::BuildSkillCell(UHorizontalBox* Container, int32 CellIndex)
{
	UBorder* Cell = WidgetTree->ConstructWidget<UBorder>();
	Cell->SetBrushColor(FLinearColor(0.0f, 0.0f, 0.0f, 0.6f));
	Cell->SetPadding(FMargin(6.0f));

	UVerticalBox* CellContent = WidgetTree->ConstructWidget<UVerticalBox>();

	UTextBlock* NumberText = WidgetTree->ConstructWidget<UTextBlock>();
	NumberText->SetText(FText::AsNumber(CellIndex + 1));
	NumberText->SetFont(FCoreStyle::GetDefaultFontStyle("Bold", 14));

	if (UVerticalBoxSlot* NumberSlot = CellContent->AddChildToVerticalBox(NumberText))
	{
		NumberSlot->SetHorizontalAlignment(HAlign_Center);
	}

	UTextBlock* NameText = WidgetTree->ConstructWidget<UTextBlock>();
	NameText->SetText(NSLOCTEXT("ShooterStatus", "EmptySlot", "—"));
	NameText->SetFont(FCoreStyle::GetDefaultFontStyle("Regular", 9));
	NameText->SetMinDesiredWidth(52.0f);
	NameText->SetJustification(ETextJustify::Center);

	if (UVerticalBoxSlot* NameSlot = CellContent->AddChildToVerticalBox(NameText))
	{
		NameSlot->SetHorizontalAlignment(HAlign_Center);
	}

	Cell->AddChild(CellContent);

	if (UHorizontalBoxSlot* CellSlot = Container->AddChildToHorizontalBox(Cell))
	{
		CellSlot->SetPadding(FMargin(3.0f, 0.0f));
	}

	SkillCellBorders.Add(Cell);
	SkillCellNumbers.Add(NumberText);
	SkillCellNames.Add(NameText);
}

void UShooterStatusUI::NativeTick(const FGeometry& MyGeometry, float InDeltaTime)
{
	Super::NativeTick(MyGeometry, InDeltaTime);

	if (!RootCanvas)
	{
		return;
	}

	AShooterCharacter* ShooterCharacter = Cast<AShooterCharacter>(GetOwningPlayerPawn());

	// without a character to poll, blank the HUD until respawn
	if (!ShooterCharacter)
	{
		RootCanvas->SetVisibility(ESlateVisibility::Collapsed);
		return;
	}

	RootCanvas->SetVisibility(ESlateVisibility::HitTestInvisible);

	// health
	HealthBar->SetPercent(ShooterCharacter->GetHealthPercent());
	HealthText->SetText(FText::Format(NSLOCTEXT("ShooterStatus", "BarValue", "{0} / {1}"),
		FText::AsNumber(FMath::RoundToInt(ShooterCharacter->GetCurrentHealth())),
		FText::AsNumber(FMath::RoundToInt(ShooterCharacter->GetMaxHealth()))));

	// mana, flashing the bar after a refused mana spend
	const bool bManaDenied = ShooterCharacter->GetTimeSinceManaDenied() < ManaDeniedFlashTime;

	ManaBar->SetFillColorAndOpacity(bManaDenied ? ManaDeniedFillColor : ManaBarFillColor);
	ManaBar->SetPercent(ShooterCharacter->GetManaPercent());
	ManaText->SetText(FText::Format(NSLOCTEXT("ShooterStatus", "BarValue", "{0} / {1}"),
		FText::AsNumber(FMath::RoundToInt(ShooterCharacter->GetCurrentMana())),
		FText::AsNumber(FMath::RoundToInt(ShooterCharacter->GetMaxMana()))));

	// cast bar
	if (ShooterCharacter->IsCastingSkill())
	{
		CastBarPanel->SetVisibility(ESlateVisibility::HitTestInvisible);
		CastText->SetText(FText::Format(NSLOCTEXT("ShooterStatus", "Casting", "Casting {0}"), ShooterCharacter->GetCastingSkillName()));
		CastBar->SetPercent(ShooterCharacter->GetCastProgress());
	}
	else
	{
		CastBarPanel->SetVisibility(ESlateVisibility::Collapsed);
	}

	// skill cells: dim empty slots, fade unaffordable ones
	const int32 NumSlots = ShooterCharacter->GetNumSkillSlots();

	for (int32 CellIndex = 0; CellIndex < SkillCellBorders.Num(); ++CellIndex)
	{
		const TSubclassOf<AShooterSkill> SkillClass = (CellIndex < NumSlots) ? ShooterCharacter->GetSkillInSlot(CellIndex) : nullptr;

		if (!SkillClass)
		{
			SkillCellNames[CellIndex]->SetText(NSLOCTEXT("ShooterStatus", "EmptySlot", "—"));
			SkillCellBorders[CellIndex]->SetRenderOpacity(0.35f);
			continue;
		}

		const AShooterSkill* SkillCDO = SkillClass->GetDefaultObject<AShooterSkill>();

		SkillCellNames[CellIndex]->SetText(SkillCDO->SkillName);
		SkillCellBorders[CellIndex]->SetRenderOpacity(SkillCDO->ManaCost > ShooterCharacter->GetCurrentMana() ? 0.55f : 1.0f);
	}
}
