// Copyright DreamMoon. All Rights Reserved.

#include "Misc/AutomationTest.h"
#if WITH_DEV_AUTOMATION_TESTS
#include "DreamNarrativeLedger.h"
#include "DreamNarrativeStageDirector.h"
#include "DreamNarrativeStageSubsystem.h"
#include "DreamStageArbiter.h"
#include "DreamStageWatchdog.h"
#include "DreamStageActor.h"
#include "Engine/World.h"
#include "Fixtures/DnaGameFixture.h"
#include "GameFramework/Actor.h"
#include "UObject/SoftObjectPath.h"

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FDnaStageAdapterIsolation, "DreamNarrative.Regression.Stage.AdapterIsolation",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FDnaStageAdapterIsolation::RunTest(const FString& Parameters)
{
	UE::DreamNarrative::Tests::FDnaStandaloneGame Game;
	AActor* Owner = Game.GetWorld()->SpawnActor<AActor>();
	UDreamNarrativeStageDirector* Story = UDreamNarrativeStageDirector::FindOrAddDirector(Owner);
	UDreamStageDirector* Skill = UDreamStageDirector::FindOrAddStagePlayer(Owner);
	if (!TestNotNull(TEXT("Story"), Story) || !TestNotNull(TEXT("Skill"), Skill)) { return false; }
	TestTrue(TEXT("Distinct directors on one owner"), Story != Skill);
	TestTrue(TEXT("Reuse the standalone player"), Skill == UDreamStageDirector::FindOrAddStagePlayer(Owner));
	Story->bManualAdvance = Skill->bManualAdvance = true;

	TArray<FString> Activity;
	const auto Handle = Game.GetLedger()->OnStageActivity.AddLambda([&](FName Name, bool bStarted, bool)
	{
		Activity.Add(Name.ToString() + (bStarted ? TEXT("+") : TEXT("-")));
	});
	FDnaStageData Data;
	Data.Duration = 1.f;
	Data.Name = TEXT("Dialogue");
	const uint32 Play = Story->Play(Data);
	Data.Name = TEXT("Attack");
	const uint32 Old = Skill->Play(Data);
	const uint32 Next = Skill->Play(Data);
	TestTrue(TEXT("Skill play replaced"), Old && Next && Old != Next);
	TestFalse(TEXT("Late callback"), Skill->StopPlay(Old));
	TestTrue(TEXT("Interrupt current skill"), Skill->StopPlay(Next));
	TestTrue(TEXT("Story remains active"), Play && Story->GetPlayNumber() == Play);
	Story->Advance(1.f);
	Game.GetLedger()->OnStageActivity.Remove(Handle);
	TestTrue(TEXT("Only narrative brackets channel pauses"), Activity == TArray<FString>{ TEXT("Dialogue+"), TEXT("Dialogue-") });
	return !HasAnyErrors();
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FDnaStageLegacyPaths, "DreamNarrative.Regression.Stage.LegacyPaths",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FDnaStageLegacyPaths::RunTest(const FString& Parameters)
{
	auto Check = [this](const TCHAR* Path, UObject* Expected)
	{
		FSoftObjectPath Reference(Path);
		Reference.FixupCoreRedirects();
		TestTrue(Path, Reference.ResolveObject() == Expected);
	};
	Check(TEXT("/Script/DreamNarrativeCore.EDnaStageEnd"), StaticEnum<EDnaStageEnd>());
	Check(TEXT("/Script/DreamNarrativeStage.EDnaStageTrack"), StaticEnum<EDnaStageTrack>());
	Check(TEXT("/Script/DreamNarrativeStage.EDnaStageVerb"), StaticEnum<EDnaStageVerb>());
	Check(TEXT("/Script/DreamNarrativeStage.DnaStageData"), FDnaStageData::StaticStruct());
	Check(TEXT("/Script/DreamNarrativeStage.DnaStageEntry"), FDnaStageEntry::StaticStruct());
	Check(TEXT("/Script/DreamNarrativeStage.DnaStageShot"), FDnaStageShot::StaticStruct());
	Check(TEXT("/Script/DreamNarrativeStage.DnaStagePose"), FDnaStagePose::StaticStruct());
	Check(TEXT("/Script/DreamNarrativeStage.DnaStageCameraPose"), FDnaStageCameraPose::StaticStruct());
	Check(TEXT("/Script/DreamNarrativeStage.DnaStageSound"), FDnaStageSound::StaticStruct());
	Check(TEXT("/Script/DreamNarrativeStage.DnaStageActor"), UDnaStageActor::StaticClass());
	Check(TEXT("/Script/DreamNarrativeStage.DreamNarrativeStageArbiter"), UDreamStageArbiter::StaticClass());
	Check(TEXT("/Script/DreamNarrativeStage.DreamNarrativeStageWatchdog"), UDreamStageWatchdog::StaticClass());
	Check(TEXT("/Script/DreamNarrativeStage.DreamNarrativeStageDirector"), UDreamNarrativeStageDirector::StaticClass());
	Check(TEXT("/Script/DreamNarrativeStage.DnaStageSection"), UDnaStageSection::StaticClass());
	return !HasAnyErrors();
}
#endif
