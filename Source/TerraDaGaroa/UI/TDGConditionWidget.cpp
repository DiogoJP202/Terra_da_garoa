// Terra da Garoa

#include "UI/TDGConditionWidget.h"

#include "Components/Image.h"
#include "Components/TextBlock.h"
#include "Materials/MaterialInstanceDynamic.h"

#define LOCTEXT_NAMESPACE "TDGInterface"

namespace
{
	FText DescribeCondition(ETDGCondition Condition)
	{
		switch (Condition)
		{
		case ETDGCondition::Stable:
			return LOCTEXT("Stable", "ESTÁVEL");
		case ETDGCondition::Hurt:
			return LOCTEXT("Hurt", "FERIDO");
		case ETDGCondition::Serious:
			return LOCTEXT("Serious", "GRAVE");
		case ETDGCondition::Critical:
			return LOCTEXT("Critical", "CRÍTICO");
		default:
			return LOCTEXT("Dead", "SEM SINAL");
		}
	}
}

UTDGConditionWidget::UTDGConditionWidget(const FObjectInitializer& ObjectInitializer)
	: Super(ObjectInitializer)
{
	// Quanto pior, mais rápido e mais fraco.
	const FLinearColor Green(FColor(0x8E, 0xB7, 0x8A));
	const FLinearColor Amber(FColor(0xCF, 0x9D, 0x58));
	const FLinearColor Red(FColor(0xD4, 0x57, 0x4A)); // Mais claro que o vermelho do papel, que sumiria no vidro escuro.
	Looks.Add(ETDGCondition::Stable, { Green, 1.f, 1.f });
	Looks.Add(ETDGCondition::Hurt, { Green, 1.4f, 0.75f });
	Looks.Add(ETDGCondition::Serious, { Amber, 1.8f, 0.55f });
	Looks.Add(ETDGCondition::Critical, { Red, 2.3f, 0.32f });
	Looks.Add(ETDGCondition::Dead, { Red, 0.f, 0.f });
}

void UTDGConditionWidget::Show(ETDGCondition Condition)
{
	const FTDGConditionLook Look = Looks.FindRef(Condition);
	Label->SetText(DescribeCondition(Condition));
	Label->SetColorAndOpacity(Look.Color);
	if (UMaterialInstanceDynamic* Monitor = Trace->GetDynamicMaterial())
	{
		Monitor->SetVectorParameterValue(TEXT("Color"), Look.Color);
		Monitor->SetScalarParameterValue(TEXT("Rate"), Look.Rate);
		Monitor->SetScalarParameterValue(TEXT("Strength"), Look.Strength);
	}
}

FText UTDGConditionWidget::GetText() const
{
	return Label->GetText();
}

#undef LOCTEXT_NAMESPACE
