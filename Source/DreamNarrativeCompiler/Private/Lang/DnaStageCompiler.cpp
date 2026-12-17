// Copyright DreamMoon. All Rights Reserved.

#include "Lang/DnaStageCompiler.h"
#include "DreamStageCompiler.h"

namespace UE::DreamNarrative::Lang
{
	namespace
	{
		// Retain original token spans. Printing and undo belong to the source document.
		DreamStage::Syntax::FStageLine StageInput(const FDnaLineNode& Node)
		{
			using namespace DreamStage::Syntax;
			FStageLine Line;
			Line.Raw = Node.Raw;
			switch (Node.Kind)
			{
			case EDnaLineKind::Stage: Line.Kind = EStageLine::Stage; break;
			case EDnaLineKind::Property: Line.Kind = EStageLine::Property; break;
			case EDnaLineKind::Duration: Line.Kind = EStageLine::Duration; break;
			case EDnaLineKind::Shots: Line.Kind = EStageLine::Shots; break;
			case EDnaLineKind::Marks: Line.Kind = EStageLine::Marks; break;
			case EDnaLineKind::Shot: Line.Kind = EStageLine::Shot; break;
			case EDnaLineKind::Track: Line.Kind = EStageLine::Track; break;
			case EDnaLineKind::StageEntry: Line.Kind = EStageLine::StageEntry; break;
			case EDnaLineKind::Restore: Line.Kind = EStageLine::Restore; break;
			case EDnaLineKind::RestoreEntry: Line.Kind = EStageLine::RestoreEntry; break;
			default: return Line; // Already diagnosed by the narrative parser.
			}
			const auto& P = Node.Payload;
			Line.Payload = { P.Name, P.WasName, P.Value, P.Modifiers.Id, P.Seconds, P.TimeStart, P.TimeEnd,
				P.bIsRange, P.bPercent, P.bEndPercent, P.Args };
			TArray<FDnaLineNode*> Children;
			Node.GetContentChildren(Children);
			for (const FDnaLineNode* Child : Children) { Line.Children.Add(StageInput(*Child)); }
			return Line;
		}
	}

	bool CompileDnaStage(const FDnaLineNode& Root, FDnaStageData& Out, FDnaDiagnosticSink& Diagnostics)
	{
		DreamStage::FStageBuild Build;
		const bool bOk = DreamStage::CompileBlock(StageInput(Root), Build, Diagnostics);
		Out = MoveTemp(Build.Performance);
		return bOk;
	}
}
