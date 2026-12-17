// Copyright DreamMoon. All Rights Reserved.

#pragma once

#include "DreamStageDirector.h"
#include "DreamNarrativeStageData.h"
#include "DreamNarrativeStageHost.h"
#include "DreamNarrativeStagePose.h"
#include "DreamNarrativeStageDirector.generated.h"

class UDreamNarrativeLedger;

/** Adapts script lookup and channel activity to the standalone director. */
UCLASS(ClassGroup = (Narrative), meta = (BlueprintSpawnableComponent))
class DREAMNARRATIVESTAGE_API UDreamNarrativeStageDirector : public UDreamStageDirector
{
	GENERATED_BODY()

public:
	void ReportActivityTo(UDreamNarrativeLedger* Ledger);

	UFUNCTION(BlueprintCallable, Category = "Narrative|Stage")
	bool PlayStage(FName Stage);

	UFUNCTION(BlueprintCallable, Category = "Narrative|Stage")
	static UDreamNarrativeStageDirector* FindOrAddDirector(AActor* Actor);

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Narrative|Stage")
	bool bPlaysStoryStages = true;

protected:
	virtual FDreamStageActivity TakeActivityReporter() override;
	virtual FDreamStageOptions GetPlaybackOptions() const override;
	virtual void BeginPlay() override;
	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;

private:
	TWeakObjectPtr<UDreamNarrativeLedger> NextActivityLedger;
};
