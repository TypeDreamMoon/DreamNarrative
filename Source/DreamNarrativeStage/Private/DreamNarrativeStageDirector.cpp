// Copyright DreamMoon. All Rights Reserved.

#include "DreamNarrativeStageDirector.h"

#include "DreamNarrativeLedger.h"
#include "DreamNarrativeSettings.h"
#include "DreamNarrativeStageModule.h"
#include "DreamNarrativeStageSubsystem.h"
#include "Engine/GameInstance.h"
#include "Engine/World.h"
#include "GameFramework/Actor.h"

FDreamStageActivity UDreamNarrativeStageDirector::TakeActivityReporter()
{
	UDreamNarrativeLedger* Ledger = NextActivityLedger.Get();
	NextActivityLedger.Reset();
	if (!Ledger)
	{
		const UGameInstance* Instance = GetWorld() ? GetWorld()->GetGameInstance() : nullptr;
		Ledger = Instance ? Instance->GetSubsystem<UDreamNarrativeLedger>() : nullptr;
	}
	if (!Ledger) { return {}; }
	return FDreamStageActivity::CreateWeakLambda(Ledger, [Ledger](FName Name, bool bStarted, bool bOnLine)
	{
		Ledger->OnStageActivity.Broadcast(Name, bStarted, bOnLine);
	});
}

FDreamStageOptions UDreamNarrativeStageDirector::GetPlaybackOptions() const
{
	const UDreamNarrativeSettings* Project = UDreamNarrativeSettings::Get();
	FDreamStageOptions Result;
	Result.AssetRoots = Project->StageAssetRoots;
	Result.MaskMaterials = Project->MaskMaterials;
	Result.LightRampFloor = Project->LightRampFloor;
	Result.WatchdogGrace = Project->StageWatchdogSeconds;
	return Result;
}

void UDreamNarrativeStageDirector::ReportActivityTo(UDreamNarrativeLedger* Ledger)
{
	NextActivityLedger = Ledger;
}

bool UDreamNarrativeStageDirector::PlayStage(FName StageName)
{
	const UWorld* World = GetWorld();
	const UGameInstance* Instance = World ? World->GetGameInstance() : nullptr;
	const UDreamNarrativeStageSubsystem* Stages = Instance ? Instance->GetSubsystem<UDreamNarrativeStageSubsystem>() : nullptr;
	const FDnaStageData* Data = Stages ? Stages->FindStage(StageName) : nullptr;
	if (!Data)
	{
		UE_LOG(LogDreamNarrativeStage, Warning, TEXT("No registered script declares a stage called %s"), *StageName.ToString());
		return false;
	}
	return Play(*Data) != 0;
}

UDreamNarrativeStageDirector* UDreamNarrativeStageDirector::FindOrAddDirector(AActor* Actor)
{
	if (!Actor)
	{
		return nullptr;
	}
	if (UDreamNarrativeStageDirector* Existing = Actor->FindComponentByClass<UDreamNarrativeStageDirector>())
	{
		return Existing;
	}
	UDreamNarrativeStageDirector* Director = NewObject<UDreamNarrativeStageDirector>(Actor, NAME_None, RF_Transient);
	Director->RegisterComponent();
	return Director;
}

void UDreamNarrativeStageDirector::BeginPlay()
{
	Super::BeginPlay();
	if (bPlaysStoryStages)
	{
		const UGameInstance* Instance = GetWorld() ? GetWorld()->GetGameInstance() : nullptr;
		if (UDreamNarrativeStageSubsystem* Stages = Instance ? Instance->GetSubsystem<UDreamNarrativeStageSubsystem>() : nullptr)
		{
			Stages->RegisterDirector(this);
		}
	}
}

void UDreamNarrativeStageDirector::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	Super::EndPlay(EndPlayReason);
	const UGameInstance* Instance = GetWorld() ? GetWorld()->GetGameInstance() : nullptr;
	if (UDreamNarrativeStageSubsystem* Stages = Instance ? Instance->GetSubsystem<UDreamNarrativeStageSubsystem>() : nullptr)
	{
		Stages->UnregisterDirector(this);
	}
}
