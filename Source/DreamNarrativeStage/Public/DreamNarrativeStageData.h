// Copyright DreamMoon. All Rights Reserved.
#pragma once

#include "CoreMinimal.h"
#include "DreamNarrativeScript.h"
#include "DreamStageData.h"
#include "DreamNarrativeStageData.generated.h"

/** The stages a script declares. */
UCLASS()
class DREAMNARRATIVESTAGE_API UDnaStageSection : public UDreamNarrativeScriptSection
{
	GENERATED_BODY()

public:
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Narrative")
	TArray<FDnaStageData> Stages;

	const FDnaStageData* FindStage(FName Stage) const { return Stages.FindByPredicate([Stage](const FDnaStageData& Each) { return Each.Name == Stage; }); }
};

namespace DreamNarrative
{
	using DreamStage::LexToString;
}
