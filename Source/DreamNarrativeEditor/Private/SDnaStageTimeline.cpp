// Copyright DreamMoon. All Rights Reserved.

#include "SDnaStageTimeline.h"
#include "DreamNarrativeEditorSettings.h"
#include "Framework/Application/SlateApplication.h"
#include "Lang/DnaEditSession.h"
#include "Lang/DnaProject.h"
#include "Lang/DnaStageCompiler.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"
#include "Styling/AppStyle.h"
#include "Widgets/Input/SButton.h"
#include "Widgets/Input/SCheckBox.h"
#include "Widgets/Input/SComboBox.h"
#include "Widgets/Input/SSpinBox.h"
#include "Widgets/Layout/SBorder.h"
#include "Widgets/Layout/SBox.h"
#include "Widgets/SBoxPanel.h"
#include "Widgets/Text/STextBlock.h"

#define LOCTEXT_NAMESPACE "SDnaStageTimeline"

using namespace UE::DreamNarrative::Lang;

// ---------------------------------------------------------------- the timeline

void SDnaStageTimeline::Construct(const FArguments& InArgs)
{
	LoadFiles(InArgs._Files);

	ChildSlot
	[
		SNew(SVerticalBox)
		+ SVerticalBox::Slot().AutoHeight().Padding(4.f)
		[
			SNew(SHorizontalBox)
			+ SHorizontalBox::Slot().AutoWidth().Padding(0.f, 0.f, 6.f, 0.f)
			[
				SNew(SComboBox<TSharedPtr<FStageOption>>)
				.OptionsSource(&Options)
				.OnGenerateWidget_Lambda([](TSharedPtr<FStageOption> Option) { return SNew(STextBlock).Text(FText::FromString(Option->Label)); })
				.OnSelectionChanged_Lambda([this](TSharedPtr<FStageOption> Option, ESelectInfo::Type) { if (Option) { SelectStage(Option->Name); } })
				[
					SNew(STextBlock).Text_Lambda([this]() { return Selected ? FText::FromString(Selected->Label) : LOCTEXT("PickStage", "Pick a stage"); })
				]
			]
			+ SHorizontalBox::Slot().AutoWidth().Padding(0.f, 0.f, 6.f, 0.f)
			[
				SNew(SCheckBox)
				.ToolTipText(LOCTEXT("LineTip", "Follow the line it is attached to (`base: line`) instead of counting in seconds"))
				.IsChecked_Lambda([this]() { return GetStage() && GetStage()->bLineRelative ? ECheckBoxState::Checked : ECheckBoxState::Unchecked; })
				.OnCheckStateChanged_Lambda([this](ECheckBoxState State)
				{
					FText Error;
					SetTimeBase(State == ECheckBoxState::Checked, PreviewLineSeconds, Error);
				})
				[
					SNew(STextBlock).Text(LOCTEXT("FollowLine", "Follows its line"))
				]
			]
			+ SHorizontalBox::Slot().AutoWidth().Padding(0.f, 0.f, 6.f, 0.f)
			[
				SNew(SBox).WidthOverride(90.f)
				[
					SNew(SSpinBox<float>)
					.ToolTipText(LOCTEXT("LineSecondsTip", "Seconds of line a line-following stage is previewed and converted against"))
					.MinValue(0.1f).MaxValue(60.f).Delta(0.1f)
					.Value_Lambda([this]() { return PreviewLineSeconds; })
					.OnValueChanged_Lambda([this](float Value) { PreviewLineSeconds = Value; Scrub(Playhead); })
				]
			]
			+ SHorizontalBox::Slot().AutoWidth().Padding(0.f, 0.f, 6.f, 0.f)
			[
				SNew(SCheckBox)
				.ToolTipText(LOCTEXT("ViewportTip", "Fly the level viewport through the stage's shots, and walk the level's actors through its blocking, as the playhead moves"))
				.IsChecked_Lambda([this]() { return ViewportPreview.IsEnabled() ? ECheckBoxState::Checked : ECheckBoxState::Unchecked; })
				.OnCheckStateChanged_Lambda([this](ECheckBoxState State) { SetPreviewInViewport(State == ECheckBoxState::Checked); })
				[
					SNew(STextBlock).Text(LOCTEXT("Viewport", "Preview in viewport"))
				]
			]
			+ SHorizontalBox::Slot().AutoWidth().Padding(2.f, 0.f)
			[
				SNew(SButton).Text(LOCTEXT("Undo", "Undo")).IsEnabled_Lambda([this]() { const auto Session = SelectedSession(); return Session && Session->CanUndo(); }).OnClicked_Lambda([this]() { Undo(); return FReply::Handled(); })
			]
			+ SHorizontalBox::Slot().AutoWidth().Padding(2.f, 0.f)
			[
				SNew(SButton).Text(LOCTEXT("Redo", "Redo")).IsEnabled_Lambda([this]() { const auto Session = SelectedSession(); return Session && Session->CanRedo(); }).OnClicked_Lambda([this]() { Redo(); return FReply::Handled(); })
			]
			+ SHorizontalBox::Slot().AutoWidth().Padding(2.f, 0.f)
			[
				SNew(SButton).Text(LOCTEXT("Save", "Save")).IsEnabled_Lambda([this]() { return HasUnsavedEdits(); }).OnClicked_Lambda([this]() { if (!SaveAll()) { ResolveConflicts(); } return FReply::Handled(); })
			]
		]
		+ SVerticalBox::Slot().AutoHeight().Padding(4.f, 0.f)
		[
			(Area = DreamStage::MakeTimeline(SharedThis(this))).ToSharedRef()
		]
		+ SVerticalBox::Slot().AutoHeight().Padding(6.f, 4.f)
		[
			SAssignNew(PoseText, STextBlock).AutoWrapText(true)
		]
		+ SVerticalBox::Slot().FillHeight(1.f).Padding(6.f, 2.f)
		[
			SNew(STextBlock).AutoWrapText(true).ColorAndOpacity(FLinearColor(0.75f, 0.55f, 0.45f)).Text_Lambda([this]() { return GetStatusText(); })
		]
	];

	if (Options.Num() > 0)
	{
		SelectStage(Options[0]->Name);
	}
}

SDnaStageTimeline::~SDnaStageTimeline()
{
	SetPreviewInViewport(false);
}

void SDnaStageTimeline::LoadFiles(const TArray<FString>& InFiles)
{
	Files = InFiles;
	if (Files.Num() == 0)
	{
		FindDnaSources(GetDnaSourceRoot(), Files);
	}
	for (const FString& File : Files)
	{
		FString Text;
		if (!FFileHelper::LoadFileToString(Text, *File))
		{
			continue;
		}
		TSharedPtr<FDnaEditSession> Session = MakeShared<FDnaEditSession>();
		Session->Open(File, Text);
		Sessions.Add(File, Session);
	}
	RefreshOptions();
}

void SDnaStageTimeline::RefreshOptions()
{
	const FName Was = GetSelectedStage();
	Options.Reset();
	Selected.Reset();
	for (const TPair<FString, TSharedPtr<FDnaEditSession>>& Pair : Sessions)
	{
		for (const FDnaLineNodePtr& Root : Pair.Value->GetDocument().Roots)
		{
			if (Root.IsValid() && Root->Kind == EDnaLineKind::Stage && !Root->Payload.Name.IsEmpty())
			{
				TSharedPtr<FStageOption> Option = MakeShared<FStageOption>();
				Option->File = Pair.Key;
				Option->Name = FName(*Root->Payload.Name);
				Option->Label = FPaths::GetBaseFilename(Pair.Key) + TEXT(" · ") + Root->Payload.Name;
				Options.Add(Option);
				if (Option->Name == Was) { Selected = Option; }
			}
		}
	}
}

TArray<FName> SDnaStageTimeline::GetStageNames() const
{
	TArray<FName> Out;
	for (const TSharedPtr<FStageOption>& Option : Options) { Out.Add(Option->Name); }
	return Out;
}

bool SDnaStageTimeline::SelectStage(FName Stage)
{
	for (const TSharedPtr<FStageOption>& Option : Options)
	{
		if (Option->Name == Stage)
		{
			// Another stage's blocking starts from where everyone stood.
			ViewportPreview.ResetActors();
			Selected = Option;
			Playhead = 0.f;
			Recompile();
			return true;
		}
	}
	return false;
}

FName SDnaStageTimeline::GetSelectedStage() const
{
	return Selected ? Selected->Name : NAME_None;
}

TSharedPtr<FDnaEditSession> SDnaStageTimeline::SelectedSession() const
{
	const TSharedPtr<FDnaEditSession>* Session = Selected ? Sessions.Find(Selected->File) : nullptr;
	return Session ? *Session : nullptr;
}

void SDnaStageTimeline::Recompile()
{
	bCompiled = false;
	Diagnostics.Reset();
	const TSharedPtr<FDnaEditSession> Session = SelectedSession();
	if (!Session)
	{
		return;
	}
	for (const FDnaLineNodePtr& Root : Session->GetDocument().Roots)
	{
		if (Root.IsValid() && Root->Kind == EDnaLineKind::Stage && FName(*Root->Payload.Name) == Selected->Name)
		{
			FDnaDiagnosticSink Sink;
			Sink.SetFilePath(Session->GetPath());
			CompileDnaStage(*Root, Compiled, Sink);
			bCompiled = true;
			for (const FDnaDiagnostic& Diagnostic : Sink.GetDiagnostics())
			{
				Diagnostics.Add(FDnaDiagnosticSink::ToLogString(Diagnostic));
			}
			break;
		}
	}
	for (const FString& Error : Session->GetParseErrors())
	{
		Diagnostics.Add(Error);
	}
	Scrub(Playhead);
}

FString SDnaStageTimeline::GetText() const
{
	const TSharedPtr<FDnaEditSession> Session = SelectedSession();
	return Session ? Session->GetText() : FString();
}

bool SDnaStageTimeline::HasUnsavedEdits() const
{
	for (const TPair<FString, TSharedPtr<FDnaEditSession>>& Pair : Sessions)
	{
		if (Pair.Value->IsDirty()) { return true; }
	}
	return false;
}

// ---------------------------------------------------------------- edits

bool SDnaStageTimeline::MoveEntry(int32 Line, float Start, float End, FText& OutError)
{
	const TSharedPtr<FDnaEditSession> Session = SelectedSession();
	const bool bOk = Session && Session->SetStageEntryTime(Line, Start, End, OutError);
	Recompile();
	return bOk;
}

bool SDnaStageTimeline::SetEntrySpan(int32 Line, float Over, FText& OutError)
{
	const TSharedPtr<FDnaEditSession> Session = SelectedSession();
	const bool bOk = Session && Session->SetStageEntrySpan(Line, Over, OutError);
	Recompile();
	return bOk;
}

bool SDnaStageTimeline::AddEntry(EDnaStageTrack Track, float Start, const FString& VerbAndArgs, FText& OutError)
{
	const TSharedPtr<FDnaEditSession> Session = SelectedSession();
	const bool bOk = Session && Session->AddStageEntry(Selected->Name.ToString(), DreamNarrative::LexToString(Track), Start, Start, false, VerbAndArgs, OutError);
	Recompile();
	return bOk;
}

bool SDnaStageTimeline::RemoveEntry(int32 Line, FText& OutError)
{
	const TSharedPtr<FDnaEditSession> Session = SelectedSession();
	const bool bOk = Session && Session->RemoveStageEntry(Line, OutError);
	Recompile();
	return bOk;
}

bool SDnaStageTimeline::SetTimeBase(bool bLine, float LineSeconds, FText& OutError)
{
	const TSharedPtr<FDnaEditSession> Session = SelectedSession();
	const bool bOk = Session && Session->SetStageTimeBase(Selected->Name.ToString(), bLine, LineSeconds, OutError);
	Playhead = 0.f;
	Recompile();
	return bOk;
}

bool SDnaStageTimeline::Undo()
{
	const TSharedPtr<FDnaEditSession> Session = SelectedSession();
	const bool bOk = Session && Session->Undo();
	Recompile();
	return bOk;
}

bool SDnaStageTimeline::Redo()
{
	const TSharedPtr<FDnaEditSession> Session = SelectedSession();
	const bool bOk = Session && Session->Redo();
	Recompile();
	return bOk;
}

bool SDnaStageTimeline::SaveAll()
{
	// All of them or none: no file is written while another one meets a change on disk.
	bool bOk = true;
	for (const TPair<FString, TSharedPtr<FDnaEditSession>>& Pair : Sessions)
	{
		FText Error;
		if (Pair.Value->IsDirty() && !Pair.Value->CanSave(Error))
		{
			Diagnostics.Add(Error.ToString());
			bOk = false;
		}
	}
	if (!bOk)
	{
		return false;
	}
	for (const TPair<FString, TSharedPtr<FDnaEditSession>>& Pair : Sessions)
	{
		FDnaEditSession& Session = *Pair.Value;
		if (!Session.IsDirty())
		{
			continue;
		}
		FText Error;
		if (!Session.Save(Error))
		{
			Diagnostics.Add(Error.ToString());
			bOk = false;
		}
	}
	return bOk;
}

TArray<FString> SDnaStageTimeline::GetConflictedFiles() const
{
	TArray<FString> Out;
	for (const TPair<FString, TSharedPtr<FDnaEditSession>>& Pair : Sessions)
	{
		if (Pair.Value->IsDirty() && Pair.Value->IsChangedOnDisk())
		{
			Out.Add(Pair.Key);
		}
	}
	return Out;
}

bool SDnaStageTimeline::DiscardEdits(const FString& File, FText& OutError)
{
	const TSharedPtr<FDnaEditSession>* Session = Sessions.Find(File);
	if (!Session || !(*Session)->Revert(OutError))
	{
		return false;
	}
	RefreshOptions();
	Recompile();
	return true;
}

bool SDnaStageTimeline::OverwriteDisk(const FString& File, FText& OutError)
{
	const TSharedPtr<FDnaEditSession>* Session = Sessions.Find(File);
	return Session && (*Session)->Save(OutError, /*bOverwriteExternal=*/true);
}

void SDnaStageTimeline::ResolveConflicts()
{
	const TArray<FString> Conflicted = GetConflictedFiles();
	if (Conflicted.Num() == 0)
	{
		return;
	}
	const UE::DreamNarrative::Editor::EDnaConflictChoice Choice = UE::DreamNarrative::Editor::AskAboutConflicts(Conflicted);
	if (Choice == UE::DreamNarrative::Editor::EDnaConflictChoice::Keep)
	{
		return;
	}
	Diagnostics.Reset();
	for (const FString& File : Conflicted)
	{
		FText Error;
		const bool bOk = Choice == UE::DreamNarrative::Editor::EDnaConflictChoice::Discard ? DiscardEdits(File, Error) : OverwriteDisk(File, Error);
		if (!bOk) { Diagnostics.Add(Error.ToString()); }
	}
}

void SDnaStageTimeline::OpenLine(int32 Line) const
{
	if (Selected)
	{
		UE::DreamNarrative::Editor::OpenSource(Selected->File, Line);
	}
}

// ---------------------------------------------------------------- the playhead

void SDnaStageTimeline::Scrub(float Time)
{
	Playhead = FMath::Max(Time, 0.f);
	const FDnaStageData* Stage = GetStage();
	Pose = Stage ? DreamNarrative::SampleDnaStage(*Stage, Playhead, Stage->bLineRelative ? PreviewLineSeconds : 1.f) : FDnaStagePose();
	if (PoseText)
	{
		const FString When = Stage && Stage->bLineRelative ? FString::Printf(TEXT("%.0f%%"), Playhead * 100.f) : FString::Printf(TEXT("%.2fs"), Playhead);
		PoseText->SetText(FText::FromString(When + TEXT("  ") + Pose.Describe()));
	}
	ViewportPreview.Apply(GetStage(), Playhead, Pose);
	if (Area)
	{
		Area->Invalidate(EInvalidateWidgetReason::Paint);
	}
}

FText SDnaStageTimeline::GetStatusText() const
{
	return Diagnostics.Num() > 0 ? FText::FromString(FString::Join(Diagnostics, TEXT("\n"))) : FText::GetEmpty();
}

void SDnaStageTimeline::SetPreviewInViewport(bool bOn)
{
	ViewportPreview.SetEnabled(bOn);
	ViewportPreview.Apply(GetStage(), Playhead, Pose);
}
#undef LOCTEXT_NAMESPACE
